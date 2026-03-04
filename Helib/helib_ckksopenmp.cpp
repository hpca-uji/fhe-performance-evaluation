#include <iostream>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <chrono>
#include <iomanip>
#include <helib/helib.h>
#include <helib/intraSlot.h>
#include "functional_units/functional_units.hpp"
#include <filesystem>
#include <sys/resource.h>
#include <NTL/thread.h>
#include <NTL/BasicThreadPool.h>
using namespace helib;
using namespace std;
namespace fs = std::filesystem; // Definir el espacio de nombres fs

#define debug false

int mod(int a, int b) {
    if (a >= 0) {
        return a % b;
    } else {
        return a - b * (a/b)+b;

    }
}

std::vector<double> vec_from_pred(uint slots, uint n, std::function<bool(uint)> pred, double val=1) {
    std::vector<double> vec = std::vector<double>(n, 0);
    for (uint i = 0; i < n; i++)
        if (pred(i))
            vec[i] = val;
    for (uint i = 0; i < log2(slots/n); i++)
        vec.insert(vec.end(), vec.begin(), vec.end());
    return vec;
}

std::vector<int64_t> vec_from_pred(uint slots, uint n, std::function<bool(uint)> pred, int64_t val=1) {
    std::vector<int64_t> vec = std::vector<int64_t>(n, 0);
    for (uint i = 0; i < n; i++)
        if (pred(i))
            vec[i] = val;
    for (uint i = 0; i < log2(slots/n); i++)
        vec.insert(vec.end(), vec.begin(), vec.end());
    return vec;
}

template<typename T>
Ctxt HEMatrixMult(Ctxt ct1, Ctxt ct2, int lado, const Context& context) {
    uint nElem = lado*lado, slots = context.getNSlots();
     Ctxt ctAB(ct1) ;
   #pragma omp parallel
    {
    #pragma omp single nowait
    {
    //uint nElem = lado*lado, slots = context.getNSlots();
    // Step 1-1 ctA0
    #if debug
    cout << "slots: " << slots << endl << "nElem: " << nElem << endl << "CKKS: " << std::is_same<T, CKKS>::value << endl;
    #endif
    Ctxt ctA0(ct1), ctB0(ct2);
    #pragma omp taskgroup
    {
    #pragma omp task shared(ctA0)
    {
    #if debug
    printf("ctA0: START - Step 1-1\n");
    #endif
    rotate(ctA0, lado-1);
    ctA0 *= Ptxt<T>(context, vec_from_pred(slots, nElem, [lado](int ell){return (unsigned)(ell-2*lado+1) < 1;}, std::is_same<T, CKKS>::value ? 1.0 : 1L));
    #if debug
    printf("ctA0: 0/%d\n", 2*lado-1);
    #endif
    #pragma omp taskloop num_tasks(2*lado-2) shared(ctA0)
    for (int k=-lado+2; k<lado; k++) {
        Ctxt ctA_temp(ct1);
        rotate(ctA_temp, -k);
        ctA_temp *= Ptxt<T>(context, vec_from_pred(slots, nElem, [lado, k](int ell){return (k>=0) ? ((unsigned)(ell-lado*k) < (lado-k)) : ((unsigned)(ell-(lado+k)*lado+k) < (lado+k));}, std::is_same<T, CKKS>::value ? 1.0 : 1L));
        #if debug
        printf("ctA0: %d/%d\n", k+lado-1, 2*lado-1);
        #endif
        #pragma omp critical
        ctA0 += ctA_temp;
    }
    #if debug
    printf("ctA0: END - Step 1-1\n");
    #endif
    }
    #pragma omp task shared(ctB0)
    {
    // Step 1-2 ctB0
    #if debug
    printf("ctB0: START - Step 1-2\n");
    #endif
    ctB0 *= Ptxt<T>(context, vec_from_pred(slots, nElem, [lado](int ell){return mod(ell, lado) == 0;}, std::is_same<T, CKKS>::value ? 1.0 : 1L));
    #if debug
    printf("ctB0: 0/%d\n", lado);
    #endif
    #pragma omp taskloop num_tasks(lado-1) shared(ctB0)
    for (int k=1; k<lado; k++) {
        Ctxt ctB_temp(ct2);
        rotate(ctB_temp, -k*lado);
        ctB_temp *= Ptxt<T>(context, vec_from_pred(slots, nElem, [lado, k](int ell){return mod(ell, lado) == k;}, std::is_same<T, CKKS>::value ? 1.0 : 1L));
        #if debug
        printf("ctB0: %d/%d\n", k, lado);
        #endif
        #pragma omp critical
        ctB0 += ctB_temp;
    }
    #if debug
    printf("ctB0: END - Step 1-2\n");
    #endif
    }
    }
    // Step 2
    #if debug
    printf("ctAB: START - Step 2\n");
    #endif
    ctAB = ctA0;
    ctAB *= ctB0;
    #if debug
    printf("ctAB: 0/%d\n", lado);
    #endif
    #pragma omp taskloop num_tasks(lado-1) shared(ctAB)
    for (int k=1; k<lado; k++) {
        Ctxt ctA0_temp = ctA0, ctA1_temp = ctA0, ctB_temp = ctB0;
        rotate(ctA0_temp, -k);
        ctA0_temp *= Ptxt<T>(context, vec_from_pred(slots, nElem, [lado, k](int ell){return (unsigned)(mod(ell, lado)) < lado-k;}, std::is_same<T, CKKS>::value ? 1.0 : 1L));
        rotate(ctA1_temp, -k+lado);
        ctA1_temp *= Ptxt<T>(context, vec_from_pred(slots, nElem, [lado, k](int ell){return (unsigned)(mod(ell, lado)-lado+k) < k;}, std::is_same<T, CKKS>::value ? 1.0 : 1L));
        ctA0_temp += ctA1_temp;
        rotate(ctB_temp, -lado*k);
        ctA0_temp *= ctB_temp;
        #if debug
        printf("ctAB: %d/%d\n", k, lado);
        #endif
        #pragma omp critical
        ctAB += ctA0_temp;
    }
    #if debug
    printf("ctAB: END - Step 2\n");
    #endif
    
    }
    }
    return ctAB;
}


// Función para extraer una submatriz de tamaño size x size desde una posición (startRow, startCol)
vector<vector<double>> extractSubmatrix(const vector<vector<double>>& matrix, int startRow, int startCol, int size) {
  vector<vector<double>> submatrix(size, vector<double>(size, 0.0));
  for (int i = 0; i < size; i++) {
      for (int j = 0; j < size; j++) {
          submatrix[i][j] = matrix[startRow + i][startCol + j];
      }
  }
  return submatrix;
}

vector<double> extractAndFlatten(const vector<vector<double>>& matrix, 
  int startRow, int startCol, int size) {
vector<double> flattened(size * size);

for (int i = 0; i < size; ++i) {
  for (int j = 0; j < size; ++j) {
    flattened[i * size + j] = matrix[startRow + i][startCol + j];
  }
}

return flattened;
}

// Función para leer una matriz desde un archivo CSV
vector<vector<double>> readMatrixFromCSV(const string& filename) {
  ifstream file(filename);
  vector<vector<double>> matrix;

  if (!file.is_open()) {
      cerr << "Error al abrir el archivo " << filename << endl;
      return matrix;
  }

  string line;
  while (getline(file, line)) {
      vector<double> row;
      stringstream ss(line);
      string value;

      while (getline(ss, value, ',')) {
          row.push_back(stod(value));
      }

      matrix.push_back(row);
  }

  file.close();
  return matrix;
}



// Función para guardar los resultados en un archivo CSV
void saveResultsToCSV(const string& filename,const string& dateResult,const string& node, double matrix, int num_threads, const string& buildType, 
  const string& hexl, const string& thread, const string& Debug, const int& m_value, const size_t& precision_value,const size_t& bits_modulus,
  const size_t& c_value,  const double time, const long max_rss,const long cpu_user,const long cpu_system, const vector<double>& dec_results) {
ofstream file(filename, ios::app); // Abrir en modo append (agregar al final del archivo)
if (!file.is_open()) {
cerr << "Error al abrir el archivo " << filename << endl;
return;
}

// Escribir la cabecera si el archivo está vacío
if (file.tellp() == 0) {
file << "Date,Node,Matrix,Num_threads,BuildType,Hexl,Thread,Debug,m_value,precision_value,bits_modulus,c_value, Time_sec,Max_rss_kb,Cpu_user_sec,Cpu_system_sec,Result ";
//for (size_t i = 0; i < dec_results.size(); i++) {
//  file << "dec_res_" << i;
//if (i < dec_results.size() - 1) file << ",";
//}
file << endl;
}

// Escribir el tiempo y los resultados
file << dateResult << ",";
file << node << ",";
file << matrix << ",";
file << num_threads << ",";
file << buildType << ",";
file << hexl << ",";
file << thread << ",";
file << debug << ",";
file << m_value << ",";
file << precision_value << ",";
file << bits_modulus << ",";
file << c_value << ",";
file << fixed << setprecision(6) << time << ",";
file << fixed << setprecision(6) << max_rss << ",";
file << fixed << setprecision(6) << cpu_user << ",";
file << fixed << setprecision(6) << cpu_system << ",";
// Abrir comillas antes de los resultados
file << "\"";
for (size_t i = 0; i < dec_results.size(); i++) {
file << fixed << setprecision(17) << dec_results[i];
//cout<< fixed << setprecision(17) << dec_results[i];
if (i < dec_results.size() - 1) file << ",";
}
// Cerrar comillas después de los resultados
file << "\"";
file << endl;

file.close();
// Obtener la ruta del directorio actual
fs::path current_path = fs::current_path();


  }


struct ResourceUsage {
  long memory_kb;
  double user_time_sec;
  double system_time_sec;
};

ResourceUsage get_resource_usage() {
  struct rusage usage;
  getrusage(RUSAGE_SELF, &usage);
 // Convertir el tiempo a milisegundos
  double user_time_sec = usage.ru_utime.tv_sec + usage.ru_utime.tv_usec / 1e6;
  double system_time_sec = usage.ru_stime.tv_sec + usage.ru_stime.tv_usec / 1e6 ;

  return {
      usage.ru_maxrss,
      user_time_sec,
      system_time_sec
  };
}


// Ejemplo de función para convertir un string en un vector de enteros
std::vector<int> parse_coeff_string(const std::string& coeff_str) {
  std::vector<int> coeffs;
  std::stringstream ss(coeff_str);
  int coeff;

  // Saltar el carácter '{'
  ss.ignore();

  // Extraer los coeficientes separados por comas
  while (ss >> coeff) {
      coeffs.push_back(coeff);
      ss.ignore();  // Ignorar la coma (',')
  }

  // Saltar el carácter '}'
  ss.ignore();

  return coeffs;
}


void printMatrixPortion(const vector<vector<double>>& matrix, 
  int max_rows = 5, 
  int max_cols = 5) {
cout << "Contenido de la matriz (" 
<< matrix.size() << "x" 
<< (matrix.empty() ? 0 : matrix[0].size()) 
<< "):" << endl;

// Limitar el número de filas y columnas a mostrar
int rows_to_show = min(max_rows, (int)matrix.size());
int cols_to_show = matrix.empty() ? 0 : min(max_cols, (int)matrix[0].size());

for (int i = 0; i < rows_to_show; ++i) {
for (int j = 0; j < cols_to_show; ++j) {
cout << matrix[i][j] << "\t";
}
if (cols_to_show < matrix[i].size()) {
cout << "... [+" << (matrix[i].size() - cols_to_show) << " cols]";
}
cout << endl;
}

if (rows_to_show < matrix.size()) {
cout << "... [+" << (matrix.size() - rows_to_show) << " rows]" << endl;
}
}


// Función para tamaño legible
static std::string human_readable_size(size_t bytes) {
    const double KB = 1024.0;
    const double MB = KB * 1024.0;
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    if (bytes < 1024) {
        oss << bytes << " B";
    } else if (bytes < 1024 * 1024) {
        oss << (bytes / KB) << " KB";
    } else {
        oss << (bytes / MB) << " MB";
    }
    return oss.str();
}


int main(int argc, char *argv[]) {



  int matrix,m_range, precision_range, bits_range, c_range;
  long max_rss,cpu_user,cpu_system;                    

  if (argc < 1) { // Verifica si se pasó el argumento
    std::cerr << "Error: Falta el argumento de cantidad de matrices." << std::endl;
    return 1;
  }

  cout<<"mostrar argumentos"<<endl;
for (int i = 0; i < argc; i++) {
  
    std::cout << "argv[" << i << "] = " << argv[i] << std::endl;
}
 
//std::string texto = argv[1];     // Primer argumento (cadena)
  string argnode = argv[1]; // Segundo argumento (convertido a entero)  
  string matrix_size = argv[2]; // Segundo argumento (convertido a entero)
  string argbuildType = argv[3]; // Segundo argumento (convertido a entero)
  string argHexl = argv[4]; // Segundo argumento (convertido a entero)
  string argThread = argv[5]; // Segundo argumento (convertido a entero)
  string argDebug = argv[6]; // Segundo argumento (convertido a entero)
  const string basePath = argv[7];
  const string dateResult= argv[8];
  string m_value = argv[9]; // Segundo argumento (convertido a entero)
  string precision_value = argv[10]; // Segundo argumento (convertido a entero)
  string bits_modulus = argv[11]; // Segundo argumento (convertido a entero)
  string c_value = argv[12]; // Segundo argumento (convertido a entero)
  //string arg_num_threads = argv[13];
  
  string file_results = basePath + "/resultados_nuevo_ckks_" + argnode + ".csv"; 


  try {
    matrix = std::stoi(matrix_size); // Convertir a entero de forma segura
    m_range = std::stoi(m_value);
    precision_range = std::stoi(precision_value);
    bits_range = std::stoi(bits_modulus);
    c_range = std::stoi(c_value);
  } catch (const exception& e) {
    cerr << "Error: No se pudo convertir los parametros en entero. " << e.what() << endl;
    return 1;
  }


cout<<"Es range"<<m_range;

  // Configura el número de hilos disponibles
 int num_threads =1;

  
//NTL::SetNumThreads(num_threads);
 




  string m1Filename = basePath + "/arrays/matrix1_1024x1024.csv";
  string m2Filename = basePath + "/arrays/matrix2_1024x1024.csv";
  
  
 // Declarar matrices fuera de los bloques if
 vector<vector<double>> m1;
 vector<vector<double>> m2;

// Verificar existencia de archivos
if (!fs::exists(m1Filename)) {
  cerr << "ERROR: No se encuentra " << m1Filename << endl;
  return 1;
}
if (!fs::exists(m2Filename)) {
  cerr << "ERROR: No se encuentra " << m2Filename << endl;
  return 1;
}


// Verificar si los archivos CSV ya existen
if (!fs::exists(m1Filename) || !fs::exists(m2Filename) )
{
  
  cout<<m1Filename+"    "+m2Filename<<endl;
  cout<<"no detecta matriz";
  // Compilar el programa
  string compileCommand = "g++ " + basePath + "/matrix_creation.cpp -o " + basePath + "/matrix_creation";
  
   int compileStatus = system(compileCommand.c_str());

  if (compileStatus != 0) {
      cerr << "Error al compilar matrix_creation.cpp" << matrix<<endl;
      return 1;
  }
      
  // Llamar al programa de creación de matrices
  string command = basePath + "/matrix_creation " + basePath;
  int execStatus = system( command.c_str());  // Convertir a const char*

  if (execStatus != 0) {
    cerr << "Error al ejecutar programa" << endl;
    return 1;
  }
  m1 = readMatrixFromCSV(m1Filename);
  m2 = readMatrixFromCSV(m2Filename);
  fs::remove(basePath+"/matrix_creation");

} else 
  {
    cout<<"cargará los archivos de matrices";
   m1 = readMatrixFromCSV(m1Filename);
   m2 = readMatrixFromCSV(m2Filename);

  }





 Context context = helib::ContextBuilder<helib::CKKS>()
    .m(m_range).precision(precision_range).bits(bits_range).c(c_range).build(); // c numero de primos, m grado del polinomio,  bits nnivel se seguridad de las operaciones para romper el cifrado
                                                   // presición establece la precision decimal,  
  
  
 long n = context.getNSlots();

  SecKey secretKey(context);
  secretKey.GenSecKey();
  
  
  
   // Serializar SecKey antes de generar matrices (opcional)
    {
        std::ostringstream oss;
        secretKey.writeTo(oss);
        std::string s = oss.str();
        size_t bytes = s.size();
        std::cout << "SecKey antes de matrices: " << bytes << " bytes ("
                  << human_readable_size(bytes) << ")\n";
    }
  
  
  addSome1DMatrices(secretKey);

  const PubKey& publicKey = secretKey;

  vector<double> v1(matrix*matrix), v2(matrix*matrix), vRes;
  





// Serializar solo matrices (opcional)
    {
        std::ostringstream oss;
        secretKey.writeMatrices(oss);  // matrices generadas
        std::string s = oss.str();
        size_t bytes = s.size();
        std::cout << "Matrices de relinearización / key-switching: " 
                  << bytes << " bytes (" << human_readable_size(bytes) << ")\n";

        std::ofstream fout("key_matrices.bin", std::ios::binary);
        fout.write(s.data(), s.size());
        fout.close();
    }

    // Serializar SecKey total (incluye matrices)
    {
        std::ostringstream oss;
        secretKey.writeTo(oss);
        std::string s = oss.str();
        size_t bytes = s.size();
        std::cout << "SecKey total (con matrices): " << bytes << " bytes ("
                  << human_readable_size(bytes) << ")\n";

        std::ofstream fout("seckey_total.bin", std::ios::binary);
        fout.write(s.data(), s.size());
        fout.close();
    }

 // Serializar PubKey
    const helib::PubKey& publicKey = secretKey;
    {
        std::ostringstream oss;
        publicKey.writeTo(oss);
        std::string s = oss.str();
        size_t bytes = s.size();
        std::cout << "PubKey: " << bytes << " bytes (" 
                  << human_readable_size(bytes) << ")\n";

        std::ofstream fout("pubkey.bin", std::ios::binary);
        fout.write(s.data(), s.size());
        fout.close();
    }



// Extraer una única submatriz desde la posición (0, 0)
v1 = extractAndFlatten(m1, 0, 0, matrix);
v2 = extractAndFlatten(m2, 0, 0, matrix);


for (size_t i = 0; i < matrix; i++) {
    cout<<"v1"<<v1[i]<<endl;
  }

for (size_t i = 0; i < matrix; i++) {
    cout<<"v2"<<v2[i]<<endl;
  }

for (size_t i = 0; i < log2(n/(matrix*matrix)); i++) {
    v1.insert(v1.end(), v1.begin(), v1.end());
    v2.insert(v2.end(), v2.begin(), v2.end());
  }


 PtxtArray p1(context, v1), p2(context, v2), pRes(context);
  Ctxt ct1(publicKey), ct2(publicKey), ctRes(publicKey);
  p1.encrypt(ct1);
  p2.encrypt(ct2);


  cout << "c1.capacity=" << ct1.capacity() << " ";
  cout << "c1.errorBound=" << ct1.errorBound() << "\n";
  cout << "c2.capacity=" << ct2.capacity() << " ";
  cout << "c2.errorBound=" << ct2.errorBound() << "\n";



  ResourceUsage initial_resources = get_resource_usage();
  auto time_start = chrono::high_resolution_clock::now();
  
 ctRes = HEMatrixMult<CKKS>(ct1, ct2, matrix, context);
  auto time_end = chrono::high_resolution_clock::now();
  ResourceUsage final_resources = get_resource_usage();
  cpu_user = final_resources.user_time_sec - initial_resources.user_time_sec;
  cpu_system = final_resources.system_time_sec - initial_resources.system_time_sec;
  max_rss=final_resources.memory_kb - initial_resources.memory_kb;
  double multiplicationTime = std::chrono::duration<double>(time_end - time_start).count();

 pRes.decrypt(ctRes, secretKey);

  pRes.store(vRes);
  vRes.resize(matrix * matrix);

  cout << "Fin de la prueba " << num_threads<<endl;
 // Función para guardar los resultados en un archivo CSV
 saveResultsToCSV( file_results, dateResult,argnode, matrix,num_threads, argbuildType, argHexl, argThread, argDebug, 
  m_range, precision_range, bits_range, c_range,multiplicationTime,max_rss,cpu_user,cpu_system,vRes );

  //int threads = NTL::AvailableThreads();
  //std::cout << "Hilos disponibles: " << threads << std::endl;
  
  //std::cout << "Soporte para threads en NTL: " 
           //   << (NTL::GetThreadPool() ? "ACTIVADO" : "DESACTIVADO") 
   //           << std::endl;
  
  






  return 0;
}
