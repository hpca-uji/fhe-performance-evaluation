#include <omp.h>
#include <iostream>
#include <chrono>
#include <iomanip>
#include <filesystem>
#include "seal/seal.h"
#include "./functional_units/functional_units.hpp"
#include <sys/resource.h>

using namespace seal;
using namespace std;
namespace fs = std::filesystem; // Definir el espacio de nombres fs



// Función para extraer una submatriz de tamaño size x size desde una posición (startRow, startCol)
vector<double> extractSubmatrixFlat(const vector<vector<double>>& matrix, int startRow, int startCol, int size) {
  vector<double> subFlat;
  subFlat.reserve(size * size); // reserva memoria para eficiencia
  for (int i = 0; i < size; i++) {
      for (int j = 0; j < size; j++) {
          subFlat.push_back(matrix[startRow + i][startCol + j]);
      }
  }
  return subFlat;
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
void saveResultsToCSV(const string& filename,const string& dateResult,const string& node, double matrix,const int& cantCPU,
			 const string& argOPENMPLIB,const string& buildType,const string& hexl, const string& zlib,const string& zstd, 				const string& libs,const string& cXX17,const string& intrin, const string& staticC, const string& gaussian, 
			 const string& alloc,const string& branching, const size_t& poly_modulus_degree,const vector<int>&	bitSize, const vector<uint64_t>&	coeff_modulus,const int& exponential_scale, const double time, const long max_rss,const long cpu_user, 
			 const long cpu_system, const vector<double>& dec_results, const double encodingTime, const double encrytionTime, const double decryptionTime, const double decodingTime) {
  ofstream file(filename, ios::app); // Abrir en modo append (agregar al final del archivo)
  if (!file.is_open()) {
      cerr << "Error al abrir el archivo " << filename << endl;
      return;
  }

  // Escribir la cabecera si el archivo está vacío
  if (file.tellp() == 0) {
      file << "Date,Node,Matrix,CPUquantity,OPENMPLIB,BuildType,Hexl,Zlib,Zstd,Libs,CXX17,Intrin,StaticC,Gaussian,Alloc,Branching,Poly_modulus_degree,bitSize,Coeff_modulus,Exponential_scale,Time,Max_rss_kb,Cpu_user_sec,Cpu_system_sec,encoding_Time,encrytion_Time,decryption_Time,decoding_Time,Result";
      
      file << endl;
  }

  // Escribir el tiempo y los resultados
  file << dateResult << ",";
  file << node << ",";
  file << matrix << ","; 
  file << cantCPU << ",";
  file << argOPENMPLIB << ",";
  file << buildType << ",";
  file << hexl << ",";
  file << zlib << ",";
  file << zstd << ",";
  file << libs << ",";
  file << cXX17 << ",";
  file << intrin << ",";
  file << staticC << ",";
  file << gaussian << ",";
  file << alloc << ",";
  file << branching << ",";
  file << poly_modulus_degree << ",";
  file << "\"";
  for (size_t i = 0; i < bitSize.size(); i++) {//fs::path 
      file << fixed << setprecision(18) << bitSize[i];

      if (i < bitSize.size() - 1) file << ",";
  }
  // Cerrar comillas después de los resultados
  file << "\",";
  // Abrir comillas antes de los resultados
  file << "\"";
  for (size_t i = 0; i < coeff_modulus.size(); i++) {//fs::path 
      file << fixed << setprecision(18) << coeff_modulus[i];
      
      if (i < coeff_modulus.size() - 1) file << ",";
  }
  // Cerrar comillas después de los resultados
  file << "\",";
  file << exponential_scale << ",";
  file << fixed << setprecision(6) << time << ",";
  file << fixed << setprecision(6) << max_rss << ",";
  file << fixed << setprecision(6) << cpu_user << ",";
  file << fixed << setprecision(6) << cpu_system << ",";
  file << fixed << setprecision(6) << encodingTime << ",";
  file << fixed << setprecision(6) << encrytionTime << ",";
  file << fixed << setprecision(6) << decryptionTime << ",";
  file << fixed << setprecision(6) << decodingTime << ",";



// Abrir comillas antes de los resultados
  file << "\"";
  for (size_t i = 0; i < dec_results.size(); i++) {
      file << fixed << setprecision(20) << dec_results[i];
      //cout<< fixed << setprecision(17) << dec_results[i];
      if (i < dec_results.size() - 1) file << ",";
  }
  // Cerrar comillas después de los resultados
  file << "\"";
  file << endl;

  file.close();
  // Obtener la ruta del directorio actual
  fs::path current_path = fs::current_path();

  // Imprimir la ruta
  std::cout << "Ubicación actual del directorio: " << current_path << std::endl;
  cout << "Datos guardados en " << filename << endl;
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

Ciphertext HEMatrixMult(SEALContext context,
                        RelinKeys relin_keys, GaloisKeys galois_keys,
                        Ciphertext ct1, Ciphertext ct2,
                        int lado, double scale) {
    Evaluator evaluator(context);
    CKKSEncoder encoder(context);
    uint nElem = lado*lado, slots = encoder.slot_count();
    Ciphertext ctA0, ctB0, ctAB;
    #pragma omp parallel
    {
    #pragma omp single nowait
    {

    #pragma omp taskgroup
    {
    #pragma omp task shared(ctA0)
    {
    try {
        // Step 1-1 ctA0
        #if debug
        printf("ctA0: START - Step 1-1\n");
        #endif
        evaluator.rotate_vector(ct1, -lado+1, galois_keys, ctA0);
        Plaintext uk;
        encoder.encode(vec_from_pred(slots, nElem, [lado](int ell){return (unsigned)(ell-2*lado+1) < 1;}, 1.0), scale, uk);
        evaluator.multiply_plain_inplace(ctA0, uk);
        evaluator.relinearize_inplace(ctA0, relin_keys);
        #if debug
        printf("ctA0: 0/%d\n", 2*lado-1);
        #endif
        #pragma omp taskloop num_tasks(2*lado-2) shared(ctA0)
        for (int k=-lado+2; k<lado; k++) {
            try {
                Ciphertext ctA_temp;
                evaluator.rotate_vector(ct1, k, galois_keys, ctA_temp);
                encoder.encode(vec_from_pred(slots, nElem, [lado, k](int ell){return (k>=0) ? ((unsigned)(ell-lado*k) < (lado-k)) : ((unsigned)(ell-(lado+k)*lado+k) < (lado+k));}, 1.0), scale, uk);
                evaluator.multiply_plain_inplace(ctA_temp, uk);
                evaluator.relinearize_inplace(ctA_temp, relin_keys);
                #if debug
                printf("ctA0: %d/%d\n", k+lado-1, 2*lado-1);
                #endif
                #pragma omp critical
                evaluator.add_inplace(ctA0, ctA_temp);
            } catch (const std::exception& e) {
                #if debug
                std::cout << "Error in HEMatMult(cA0[" << k+lado-1 << "]): " << e.what() << std::endl;
                #endif
            }
        }
        #if debug
        printf("ctA0: END - Step 1-1\n");
        #endif
    } catch (const std::exception& e) {
        std::cout << "Error in HEMatMult(cA0[0]): " << e.what() << std::endl;
    }
    }
    #pragma omp task shared(ctB0)
    {
    try {
        // Step 1-2 ctB0
        #if debug
        printf("ctB0: START - Step 1-2\n");
        #endif
        Plaintext vk;
        encoder.encode(vec_from_pred(slots, nElem, [lado](int ell){return mod(ell, lado) == 0;}, 1.0), scale, vk);
        evaluator.multiply_plain(ct2, vk, ctB0);
        evaluator.relinearize_inplace(ctB0, relin_keys);
        #if debug
        printf("ctB0: 0/%d\n", lado);
        #endif
        #pragma omp taskloop num_tasks(std::min(omp_get_max_threads(), lado-1)) shared(ctB0)

        for (int k=1; k<lado; k++) {
            try {
                Ciphertext ctB_temp;
                evaluator.rotate_vector(ct2, k*lado, galois_keys, ctB_temp);
                encoder.encode(vec_from_pred(slots, nElem, [lado, k](int ell){return mod(ell, lado) == k;}, 1.0), scale, vk);
                evaluator.multiply_plain_inplace(ctB_temp, vk);
                evaluator.relinearize_inplace(ctB_temp, relin_keys);
                #if debug
                printf("ctB0: %d/%d\n", k, lado);
                #endif
                #pragma omp critical
                evaluator.add_inplace(ctB0, ctB_temp);
            } catch (const std::exception& e) {
                #if debug
                std::cout << "Error in HEMatMult(cB0[" << k << "]): " << e.what() << std::endl;
                #endif
            }
        }
        #if debug
        printf("ctB0: END - Step 1-2\n");
        #endif
    } catch (const std::exception& e) {
        std::cout << "Error in HEMatMult(cB0[0]): " << e.what() << std::endl;
    }
    }
    }
    // Step 2
    try {
        #if debug
        printf("ctAB: START - Step 2\n");
        #endif
        evaluator.multiply(ctA0, ctB0, ctAB);
        evaluator.relinearize_inplace(ctAB, relin_keys);
        #if debug
        printf("ctAB: 0/%d\n", lado);
        #endif
	#pragma omp taskloop num_tasks(std::min(omp_get_max_threads(), lado-1)) shared(ctAB)
     
        for (int k=1; k<lado; k++) {
            try {
                Plaintext uk;
                Ciphertext ctA0_temp, ctA1_temp, ctB_temp, ctAB_temp;
                evaluator.rotate_vector(ctA0, k, galois_keys, ctA0_temp);
                encoder.encode(vec_from_pred(slots, nElem, [lado, k](int ell){return (unsigned)(mod(ell, lado)) < lado-k;}, 1.0), scale, uk);
                evaluator.multiply_plain_inplace(ctA0_temp, uk);
                evaluator.relinearize_inplace(ctA0_temp, relin_keys);
                evaluator.rotate_vector(ctA0, k-lado, galois_keys, ctA1_temp);
                encoder.encode(vec_from_pred(slots, nElem, [lado, k](int ell){return (unsigned)(mod(ell, lado)-lado+k) < k;}, 1.0), scale, uk);
                evaluator.multiply_plain_inplace(ctA1_temp, uk);
                evaluator.relinearize_inplace(ctA1_temp, relin_keys);
                evaluator.add_inplace(ctA0_temp, ctA1_temp);
                evaluator.rotate_vector(ctB0, lado*k, galois_keys, ctB_temp);
                evaluator.multiply(ctA0_temp, ctB_temp, ctAB_temp);
                evaluator.relinearize_inplace(ctAB_temp, relin_keys);
                #if debug
                printf("ctAB: %d/%d\n", k, lado);
                #endif
                #pragma omp critical
                {
                while (ctAB.scale() != ctAB_temp.scale()) {
                    Plaintext pt;
                    if (ctAB.scale() > ctAB_temp.scale()) {
                        encoder.encode(1.0, ctAB.scale()/ctAB_temp.scale(), pt);
                        evaluator.multiply_plain_inplace(ctAB_temp, pt);
                    } else {
                        encoder.encode(1.0, ctAB_temp.scale()/ctAB.scale(), pt);
                        evaluator.multiply_plain_inplace(ctAB, pt);
                    }
                }
                evaluator.add_inplace(ctAB, ctAB_temp);
                }
            } catch (const std::exception& e) {
                #if debug
                std::cout << "Error in HEMatMult(ctAB[" << k << "]): " << e.what() << std::endl;
                #endif
            }
        }
        #if debug
        printf("ctAB: END - Step 2\n");
        #endif
    } catch (const std::exception& e) {
        #if debug
        std::cout << "Error in HEMatMult(ctAB[0]): " << e.what() << std::endl;
        #endif
    }
    
    }
    }
    return ctAB;
}












int main(int argc, char *argv[]) {
  
  //std::string texto = argv[1];     // Primer argumento (cadena)
  //string matrix_size = (argv[1]); // Segundo argumento (convertido a entero)
                

  if (argc < 1) { // Verifica si se pasó el argumento
    std::cerr << "Error: Falta el argumento de cantidad de matrices." << std::endl;
    return 1;
}
//std::string texto = argv[1];     // Primer argumento (cadena)
string argnode = argv[1]; // Segundo argumento (convertido a entero)
string matrix_size = argv[2]; // Segundo argumento (convertido a entero)
string argbuildType = argv[3]; // Segundo argumento (convertido a entero)
string argHexl = argv[4]; // Segundo argumento (convertido a entero)
string argZlib = argv[5]; // Segundo argumento (convertido a entero)
string argZstd = argv[6]; // Segundo argumento (convertido a entero)
string argLibs = argv[7]; // Segundo argumento (convertido a entero)
string argCXX17 = argv[8]; // Segundo argumento (convertido a entero)
string argIntrin = argv[9]; // Segundo argumento (convertido a entero)
string argStaticC = argv[10]; // Segundo argumento (convertido a entero)
string argGaussian = argv[11]; // Segundo argumento (convertido a entero)
string argAlloc = argv[12]; // Segundo argumento (convertido a entero)
string argBranching = argv[13]; // Segundo argumento (convertido a entero)
const string basePath = argv[14];
const string dateResult= argv[15];
string coeff = argv[16]; // Segundo argumento (convertido a entero)
string poly_modulus= argv[17]; // Segundo argumento (convertido a entero)
string exponential = argv[18]; // Segundo argumento (convertido a entero)
string argOPENMPLIB = argv[19];
int matrix=0;
long max_rss,cpu_user,cpu_system;      
string file_results = basePath + "/resultados_ckksnuevo_" + argnode + ".csv"; 

try {
    matrix = stoi(matrix_size); // Convertir a entero de forma segura
    
} catch (const exception& e) {
    cerr << "Error: No se pudo convertir VAR2 a un número válido. " << e.what() << endl;
    return 1;
}
  


// Convertir el string a un vector de enteros
  std::vector<int> bitSize = parse_coeff_string(coeff);
  // Convertir desde string (argv[]) a tipos numéricos
  size_t poly_modulus_degree = std::stoul(poly_modulus);  // string -> size_t
  int exponential_scale = std::stoi(exponential);        
  size_t word_sz = 0;
  EncryptionParameters parms(scheme_type::ckks);
  //size_t poly_modulus_degree = 8192;
  parms.set_poly_modulus_degree(poly_modulus_degree);

  //vector<Modulus> coeff_moduluss = CoeffModulus::Create(poly_modulus_degree, coeff_modulus);
  //vector<Modulus> coeff_modulus = CoeffModulus::BFVDefault(poly_modulus_degree);
  //parms.set_coeff_modulus(coeff_moduluss);
  
  //parms.set_coeff_modulus(CoeffModulus::Create(poly_modulus_degree, coeff_modulus));
 
  
    std::vector<seal::Modulus> coeff_modulus;
    
    coeff_modulus.push_back(seal::Modulus(1152921504606748673ULL));
    coeff_modulus.push_back(seal::Modulus(576460752302080001ULL));
    coeff_modulus.push_back(seal::Modulus(576460752308273153ULL));
    coeff_modulus.push_back(seal::Modulus(576460752302473217ULL));
    coeff_modulus.push_back(seal::Modulus(576460752304439297ULL));
    
    
    parms.set_coeff_modulus(coeff_modulus);
    double scale = pow(2.0, exponential_scale);
  SEALContext context(parms);
  
  vector<uint64_t> coeff_modulus_vals;
    for (const auto &mod : coeff_modulus) {
       coeff_modulus_vals.push_back(mod.value());
    }
  

  
  
  parms = context.first_context_data()->parms();
    auto &plain_modulus = parms.plain_modulus();
    poly_modulus_degree = parms.poly_modulus_degree();

    cout << "Generating secret/public keys: ";
    KeyGenerator keygen(context);
    cout << "Done" << endl;

    auto secret_key = keygen.secret_key();
    PublicKey public_key;
    keygen.create_public_key(public_key);

    RelinKeys relin_keys;
    GaloisKeys gal_keys;

    chrono::high_resolution_clock::time_point time_start, time_end;
    chrono::microseconds time_diff;

    if (context.using_keyswitching())
    {
        /*
        Generate relinearization keys.
        */
        cout << "Generating relinearization keys: ";
        time_start = chrono::high_resolution_clock::now();
        keygen.create_relin_keys(relin_keys);
        time_end = chrono::high_resolution_clock::now();
        
        time_diff = chrono::duration_cast<chrono::microseconds>(time_end - time_start);
        cout << "Done [" << time_diff.count() << " microseconds]" << endl;

        if (!context.key_context_data()->qualifiers().using_batching)
        {
            cout << "Given encryption parameters do not support batching." << endl;
            return 0;
        }

        /*
        Generate Galois keys. In larger examples the Galois keys can use a lot of
        memory, which can be a problem in constrained systems. The user should
        try some of the larger runs of the test and observe their effect on the
        memory pool allocation size. The key generation can also take a long time,
        as can be observed from the print-out.
        */
        cout << "Generating Galois keys: ";
        time_start = chrono::high_resolution_clock::now();
        keygen.create_galois_keys(gal_keys);
        time_end = chrono::high_resolution_clock::now();
        time_diff = chrono::duration_cast<chrono::microseconds>(time_end - time_start);
        cout << "Done [" << time_diff.count() << " microseconds]" << endl;
    }

  
 Encryptor encryptor(context, public_key);
    Decryptor decryptor(context, secret_key);
    Evaluator evaluator(context);
    CKKSEncoder encoder(context);
    size_t slots = encoder.slot_count();
   

    uint lado = matrix;
    vector<double> vector1, vector2, vectorRes;







  string m1Filename = basePath + "/arrays/matrix1_1024x1024.csv";
  string m2Filename = basePath + "/arrays/matrix2_1024x1024.csv";
  
 vector<vector<double>> m1;
 vector<vector<double>> m2;


 // Verificar si los archivos CSV ya existen
 if (!fs::exists(m1Filename) || !fs::exists(m2Filename) )
  {
    std::cerr << "Error al crear la carpeta: ";
            return 1;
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
     m1 = readMatrixFromCSV(m1Filename);
     m2 = readMatrixFromCSV(m2Filename);
    }


// Extraer una única submatriz desde la posición (0, 0)
  vector1 = extractSubmatrixFlat(m1, 0, 0, matrix);
  vector2 = extractSubmatrixFlat(m2, 0, 0, matrix);


  
for (size_t i=0; i < log2(slots/(lado*lado)); i++)
    {
        vector1.insert(vector1.end(), vector1.begin(), vector1.end());
        vector2.insert(vector2.end(), vector2.begin(), vector2.end());
    }
   

    Plaintext plain(poly_modulus_degree, 0);
    Plaintext plain1(poly_modulus_degree, 0);
    Plaintext plain2(poly_modulus_degree, 0);
    time_start = chrono::high_resolution_clock::now();
    encoder.encode(vector1, scale, plain1);
    encoder.encode(vector2, scale, plain2);
    time_end = chrono::high_resolution_clock::now();
    double encodingTime = std::chrono::duration<double>(time_end - time_start).count();
    

    Ciphertext ct1(context), ct2(context);
    time_start = chrono::high_resolution_clock::now();
    encryptor.encrypt(plain1, ct1);
    encryptor.encrypt(plain2, ct2);
    time_end = chrono::high_resolution_clock::now();
    double encrytionTime = std::chrono::duration<double>(time_end - time_start).count();
    
    
    Ciphertext ctRes;
    ResourceUsage initial_resources = get_resource_usage();
    time_start = chrono::high_resolution_clock::now();
    ctRes = HEMatrixMult(context, relin_keys, gal_keys, ct1, ct2, lado, scale);
    time_end = chrono::high_resolution_clock::now();
    ResourceUsage final_resources = get_resource_usage();
    cpu_user = final_resources.user_time_sec - initial_resources.user_time_sec;
    cpu_system = final_resources.system_time_sec - initial_resources.system_time_sec;
    max_rss=final_resources.memory_kb - initial_resources.memory_kb;
    double multiplicationTime = std::chrono::duration<double>(time_end - time_start).count();

    
    cout << "Decrypting result: ";
    time_start = chrono::high_resolution_clock::now();
    Plaintext plainRes;
    decryptor.decrypt(ctRes, plainRes);
    time_end = chrono::high_resolution_clock::now();
    double decryptionTime = std::chrono::duration<double>(time_end - time_start).count();

    
    cout << "Decoding result: ";
    time_start = chrono::high_resolution_clock::now();
    encoder.decode(plainRes, vectorRes);
    time_end = chrono::high_resolution_clock::now();
    double decodingTime = std::chrono::duration<double>(time_end - time_start).count();

    
    vectorRes.resize(lado * lado);

int cantCPU= omp_get_max_threads();

  // Función para guardar los resultados en un archivo CSV
 saveResultsToCSV( file_results, dateResult,argnode, matrix,cantCPU,argOPENMPLIB,argbuildType, argHexl, argZlib,argZstd, argLibs, argCXX17, argIntrin,argStaticC, argGaussian, argAlloc, argBranching,poly_modulus_degree,bitSize,coeff_modulus_vals,exponential_scale,multiplicationTime,max_rss,cpu_user,cpu_system,vectorRes,
                  encodingTime,encrytionTime,decryptionTime,decodingTime);



  return 0;
}
