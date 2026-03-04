#include "openfhe.h"
#include <functional>
#include <omp.h>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <filesystem>
#include <sys/resource.h>
using namespace lbcrypto;
using namespace std;
namespace fs = std::filesystem; 
#define debug false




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
void saveResultsToCSV(const string& filename,const string& dateResult,const string& node, size_t matrix, const int& cantCPU, const string& buildType, 
                      const string& BE4,const string& BE2, const string& OPENMP, const string& OPENMPLIB, const string& NATIVEOPT,const string& NATIVE_SIZE,
                      const string& TCM, const string& HEXL, const string& NTL, const string& argMATHBACKEND, const int& multDepth, const usint& scaleModSize, const int& batchSize,
                       const int& RimgDim, const string& rescaleTech, const int& firstMod, const double time, const long max_rss,const long cpu_user,const long cpu_system, const vector<double>& dec_results) {
  ofstream file(filename, ios::app); // Abrir en modo append (agregar al final del archivo)
  if (!file.is_open()) {
      cerr << "Error al abrir el archivo " << filename << endl;
      return;
  }

  // Escribir la cabecera si el archivo está vacío
  if (file.tellp() == 0) {
      file << "Date,Node,Matrix,CPUquantity,BuildType,BE4,BE2,OPENMP,OPENMPLIB,NATIVEOPT,NATIVE_SIZE,TCM,HEXL,NTL,MATHBACKEND,MultDepth,ScaleModSize,BatchSize,RimgDim,ScalingTechnique,FirstModSize,Time,Max_rss_kb,Cpu_user_sec,Cpu_system_sec,Result ";

      file << endl;
  }

  // Escribir el tiempo y los resultados
  file << dateResult << ",";
  file << node << ",";
  file << matrix << ",";
  file << cantCPU << ",";
  file << buildType << ",";
  file << BE4 << ",";
  file << BE2 << ",";
  file << OPENMP << ",";
  file << OPENMPLIB << ",";
  file << NATIVEOPT << ",";
  file << NATIVE_SIZE << ",";
  file << TCM << ",";
  file << HEXL << ",";
  file << NTL << ",";
  file << argMATHBACKEND << ",";
  file << multDepth << ",";
  file << scaleModSize << ",";
  file << batchSize << ",";
  file << RimgDim << ",";
  file << rescaleTech << ",";
  file << firstMod << ",";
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

  // Imprimir la ruta
  std::cout << "Ubicación actual del directorio: " << current_path << std::endl;
  cout << "Datos guardados en " << filename << endl;
}


struct ResourceUsage {
  long memory_kb;
  long user_time_msec;
  long system_time_msec;
};

ResourceUsage get_resource_usage() {
  struct rusage usage;
  getrusage(RUSAGE_SELF, &usage);
 // Convertir el tiempo a milisegundos
  long user_time_msec = usage.ru_utime.tv_sec * 1000L + usage.ru_utime.tv_usec / 1000L;
  long system_time_msec = usage.ru_stime.tv_sec * 1000L + usage.ru_stime.tv_usec / 1000L;

  return {
      usage.ru_maxrss,
      user_time_msec,
      system_time_msec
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

std::set<int> RotationReduce(int rot, usint slots, bool reduceRotationNegative=true) {
    if (slots == 0)
        OPENFHE_THROW("slots must be greater than 0");
    rot = mod(rot, slots);
    if (rot==0)
        return {};
    int tam = (int)ceil(log2(slots));
    std::set<int> ret;
    if (reduceRotationNegative) {
        int r=0;
        for (int i=rot; i>0; i>>=1)
            if (i & 1)
                r++;
        if (r > tam/2)
            rot = rot-slots;
        if (rot < 0) {
            for (int i=0; i<tam; i++)
                if (-rot & (1<<i))
                    ret.insert(-(1<<i));
        } else
            for (int i=0; i<tam; i++)
                if (rot & (1<<i))
                    ret.insert((1<<i));
    } else
        for (int i=0; i<tam; i++)
            if (rot & (1<<i))
                ret.insert((1<<i));
    return ret;
}

std::set<int> RotationsReduce(std::set<int> rotations, usint slots, bool reduceRotationNegative=true) {
    std::set<int> ret;
    for (int rot : rotations)
        for (int i : RotationReduce(rot, slots, reduceRotationNegative))
            ret.insert(i);
    return ret;
}

//Saca las claves de rotacion que necesita el algoritmo
std::set<int> RotationsHEMatrixMultiplication(usint lado, bool reduceRotation=false, bool reduceRotationNegative=true) {
    #if debug
    printf("RotationsHEMatrixMultiplication(%d, %d, %d)\n", lado, reduceRotation, reduceRotationNegative);
    #endif
    std::set<int> ret;
    for (int i=1; i<lado; i++) {
        ret.insert(i-lado);
        ret.insert(i);
        ret.insert(i*lado);
    }
    if (reduceRotation)
        ret = RotationsReduce(ret, pow(lado, 2), reduceRotationNegative);
    return ret;
}

template <class Element>
Ciphertext<Element> EvalMultVect(Ciphertext<Element> ct, std::vector<double> v) {
    auto cc = ct->GetCryptoContext();
    return cc->EvalMult(ct, cc->MakeCKKSPackedPlaintext(v, ct->GetNoiseScaleDeg(), 0, nullptr, ct->GetSlots()));
}

template <class Element>
Ciphertext<Element> EvalMultVect(Ciphertext<Element> ct, std::vector<int64_t> v) {
    auto cc = ct->GetCryptoContext();
    return cc->EvalMult(ct, cc->MakePackedPlaintext(v, ct->GetNoiseScaleDeg(), 0, nullptr, ct->GetSlots()));
}

std::vector<double> vec_from_pred(uint n, std::function<bool(uint)> pred, double val=1) {
    std::vector<double> vec = std::vector<double>(n, 0);
    #pragma omp taskloop shared(vec) num_tasks(n)
    for (uint i = 0; i < n; i++)
        if (pred(i))
            vec[i] = val;
    return vec;
}

std::vector<int64_t> vec_from_pred(uint n, std::function<bool(uint)> pred, int64_t val=1) {
    std::vector<int64_t> vec = std::vector<int64_t>(n, 0);
    #pragma omp taskloop shared(vec) num_tasks(n)
    for (uint i = 0; i < n; i++)
        if (pred(i))
            vec[i] = val;
    return vec;
}

template <class Element>
Ciphertext<Element> EvalRotateOpt(Ciphertext<Element> ct, int rot, bool reduceRotation=false, bool reduceRotationNegative=true) {
    #if debug
    printf("EvalRotateOpt(%zu, %d, %d, %d)\n", ct->GetSlots(), rot, reduceRotation, reduceRotationNegative);
    #endif
    if (rot == 0)
        return ct;
    else if (reduceRotation) {
        auto cc = ct->GetCryptoContext();
        for (int i : RotationReduce(rot, ct->GetSlots(), reduceRotationNegative))
            ct = cc->EvalRotate(ct, i);
        return ct;
    } else {
        return ct->GetCryptoContext()->EvalRotate(ct, rot);
    }
}

//Algoritmo a utilizar
template <class Element>
Ciphertext<Element> HEMatMult(Ciphertext<Element> ct1, Ciphertext<Element> ct2, int lado,
                              bool reduceRotation=false, bool reduceRotationNegative=true) {
    Ciphertext<Element> ctAB;
    #pragma omp parallel
    {
    #pragma omp single nowait
    {
    auto cc = ct1->GetCryptoContext();
    uint nElem = lado*lado;
    // Step 1
    Ciphertext<Element> ctA0, ctB0;
    #pragma omp taskgroup
    {
    #pragma omp task shared(ctA0)
    {
    try {
        // Step 1-1 ctA0
        #if debug
        printf("ctA0: START - Step 1-1\n");
        #endif
        ctA0 = EvalMultVect(EvalRotateOpt(ct1, -lado+1, reduceRotation, reduceRotationNegative), vec_from_pred(nElem, [lado](int ell){return (unsigned)(ell-2*lado+1) < 1;}, (ct1->GetEncodingType() == CKKS_PACKED_ENCODING ? 1.0 : int64_t(1))));
        #if debug
        printf("ctA0: 0/%d\n", 2*lado-1);
        #endif
        #pragma omp taskloop num_tasks(OpenFHEParallelControls.GetThreadLimit(2*lado-2)) shared(ctA0)
        for (int k=-lado+2; k<lado; k++){
            try {
                auto ctA_temp = EvalMultVect(EvalRotateOpt(ct1, k, reduceRotation, reduceRotationNegative), vec_from_pred(nElem, [lado, k](int ell){return (k>=0) ? ((unsigned)(ell-lado*k) < (lado-k)) : ((unsigned)(ell-(lado+k)*lado+k) < (lado+k));}, (ct1->GetEncodingType() == CKKS_PACKED_ENCODING ? 1.0 : int64_t(1))));
                #if debug
                printf("ctA0: %d/%d\n", k+lado-1, 2*lado-1);
                #endif
                #pragma omp critical
                ctA0 += ctA_temp;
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
        ctB0 = EvalMultVect(ct2, vec_from_pred(nElem, [lado](int ell){return mod(ell, lado) == 0;}, (ct1->GetEncodingType() == CKKS_PACKED_ENCODING ? 1.0 : int64_t(1))));
        #if debug
        printf("ctB0: 0/%d\n", lado);
        #endif
        #pragma omp taskloop num_tasks(OpenFHEParallelControls.GetThreadLimit(lado-1)) shared(ctB0)
        for (int k=1; k<lado; k++) {
            try {
                auto ctB_temp = EvalMultVect(EvalRotateOpt(ct2, k*lado, reduceRotation, reduceRotationNegative), vec_from_pred(nElem, [lado, k](int ell){return mod(ell, lado) == k;}, (ct1->GetEncodingType() == CKKS_PACKED_ENCODING ? 1.0 : int64_t(1))));
                #if debug
                printf("ctB0: %d/%d\n", k, lado);
                #endif
                #pragma omp critical
                ctB0 += ctB_temp;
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
        ctAB = cc->EvalMult(ctA0, ctB0);
        #if debug
        printf("ctAB: 0/%d\n", lado);
        #endif
        #pragma omp taskloop num_tasks(OpenFHEParallelControls.GetThreadLimit(lado-1)) shared(ctAB)
        for (int k=1; k<lado; k++) {
            try {
                auto ctAB_temp = cc->EvalMult(cc->EvalAdd(EvalMultVect(EvalRotateOpt(ctA0, k, reduceRotation, reduceRotationNegative), vec_from_pred(nElem, [lado, k](int ell){return (unsigned)(mod(ell, lado)) < lado-k;}, (ct1->GetEncodingType() == CKKS_PACKED_ENCODING ? 1.0 : int64_t(1)))),
                                                          EvalMultVect(EvalRotateOpt(ctA0, k-lado, reduceRotation, reduceRotationNegative), vec_from_pred(nElem, [lado, k](int ell){return (unsigned)(mod(ell, lado)-lado+k) < k;}, (ct1->GetEncodingType() == CKKS_PACKED_ENCODING ? 1.0 : int64_t(1))))),
                                              EvalRotateOpt(ctB0, lado*k, reduceRotation, reduceRotationNegative));
                #if debug
                printf("ctAB: %d/%d\n", k, lado);
                #endif
                #pragma omp critical
                ctAB += ctAB_temp;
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

 if (argc < 1) { // Verifica si se pasó el argumento
    std::cerr << "Error: Falta el argumento de cantidad de matrices." << std::endl;
    return 1;
}


//std::string texto = argv[1];     // Primer argumento (cadena)
string argnode = argv[1]; // Segundo argumento (convertido a entero)
string argmatrix_size = argv[2]; // Segundo argumento (convertido a entero)
string argbuildType = argv[3]; // Segundo argumento (convertido a entero)
string argBE4 = argv[4]; // Segundo argumento (convertido a entero)
string argBE2 = argv[5]; // Segundo argumento (convertido a entero)
string argOPENMP = argv[6]; // Segundo argumento (convertido a entero)
string argOPENMPLIB = argv[7]; // Segundo argumento (convertido a entero)
string argNATIVEOPT = argv[8]; // Segundo argumento (convertido a entero)
string argNATIVE_SIZE = argv[9]; // Segundo argumento (convertido a entero)
string argTCM = argv[10]; // Segundo argumento (convertido a entero)
string argHEXL = argv[11]; // Segundo argumento (convertido a entero)
string argNTL = argv[12]; // Segundo argumento (convertido a entero)
string argMATHBACKEND = argv[13]; // Segundo argumento (convertido a entero)
string argmultDepth = argv[14]; // Segundo argumento (convertido a entero)
string argbatchSize = argv[15]; // Segundo argumento (convertido a entero)
const string basePath = argv[16];
const string dateResult= argv[17];
long max_rss,cpu_user,cpu_system;
string file_results = basePath + "/resultados_ckks_" + argnode + ".csv"; 



size_t matrixSize=0;
uint32_t multDepth = 0,batchSize = 0;
cout<<"argmultDepth:"<<argmultDepth;
cout<<"argbatchSize:"<<argbatchSize;


try {
    matrixSize = std::stoull(argmatrix_size); // Convertir a entero de forma segura
    multDepth = std::stoi(argmultDepth);
    batchSize = std::stoi(argbatchSize);
  
   
} catch (const exception& e) {
    cerr << "Error: No se pudo convertir  a un número válido. " << argmultDepth<<argbatchSize<< e.what() << endl;
    return 1;
}


// Definir los nombres de los archivos de matrices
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
        cerr << "Error al compilar matrix_creation.cpp" << matrixSize<<endl;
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









// 1. Configuración del contexto CKKS
    //uint32_t multDepth = 4;       // Suficiente para multiplicación de matrices 4x4
           // Precisión suficiente para valores [0,1]
    //uint32_t batchSize = 16;      // 4x4 = 16 elementos
    
   #if NATIVEINT == 128
    ScalingTechnique rescaleTech = FIXEDAUTO;
    usint dcrtBits               = 78;
    usint firstMod               = 89;
    uint32_t RimgDim             = 15;
    #else
    ScalingTechnique rescaleTech = FLEXIBLEAUTO;
    usint dcrtBits               = 59;
    usint firstMod               = 60;
    uint32_t RimgDim             = 14;
    #endif
    
    // Detectar automáticamente el entorno
   // if (argHEXL == "ON") {
  //  batchSize = 8192;
    //std::cout << "Modo HEXL: batchSize = " << batchSize << std::endl;
    //}
    
    CCParams<CryptoContextCKKSRNS> parameters;
    parameters.SetRingDim(1 << RimgDim); // 32768 slots
    parameters.SetScalingModSize(dcrtBits);
    parameters.SetScalingTechnique(rescaleTech);
    parameters.SetFirstModSize(firstMod);
   parameters.SetMultiplicativeDepth(multDepth);
    //parameters.SetScalingModSize(scaleModSize);
    parameters.SetBatchSize(batchSize);
   
    CryptoContext<DCRTPoly> cc = GenCryptoContext(parameters);
    cc->Enable(PKE);
    cc->Enable(KEYSWITCH);
    cc->Enable(LEVELEDSHE);
    cc->Enable(ADVANCEDSHE);
   
    // 2. Generación de claves
    auto keys = cc->KeyGen();
    cc->EvalMultKeyGen(keys.secretKey);
    
   
#if WITH_HEXL_ENABLED
    std::cout << "✅ HEXL está habilitado y enlazado." << std::endl;
#else
    std::cout << "❌ HEXL NO está habilitado." << std::endl;
#endif
cout<<"batchSize"<<batchSize;
    // Tamaño de las matrices (4x4)
   const size_t totalElements = matrixSize * matrixSize;
  


  
 // Generate rotation keys needed for 4x4 matrix multiplication
    std::vector<int> rotations;
    for (int rot : RotationsHEMatrixMultiplication(matrixSize, false, false)) {
       rotations.push_back(rot);
   }
   cc->EvalRotateKeyGen(keys.secretKey, rotations);
    
//std::set<int> rots = RotationsHEMatrixMultiplication(matrixSize, false, false);
    #if debug
        std::cout << "Rotations: ";
        for (int r : rots)
            std::cout << r << " ";
        std::cout << std::endl;
    #endif
  //  cc->EvalRotateKeyGen(keys.secretKey, std::vector<int>(rots.begin(), rots.end()));
    
    // 4. Crear matrices de prueba 4x4 con valores entre 0 y 1
    std::vector<std::vector<double>> matrix1 = extractSubmatrix(m1, 0, 0, matrixSize);
    std::vector<std::vector<double>> matrix2 = extractSubmatrix(m2, 0, 0, matrixSize);

    // 5. Aplanar matrices (row-major) y cifrar
    std::vector<double> flatMatrix1, flatMatrix2;
    for (const auto& row : matrix1) {
        flatMatrix1.insert(flatMatrix1.end(), row.begin(), row.end());
    }
    for (const auto& row : matrix2) {
        flatMatrix2.insert(flatMatrix2.end(), row.begin(), row.end());
    }
    
    // Codificar y cifrar
    Plaintext pt1 = cc->MakeCKKSPackedPlaintext(flatMatrix1);
    Plaintext pt2 = cc->MakeCKKSPackedPlaintext(flatMatrix2);
    
    

    //cam
    auto ciphertext1 = cc->Encrypt(pt1,keys.publicKey );
    auto ciphertext2 = cc->Encrypt(pt2,keys.publicKey );





    
    
    // 6. Multiplicación matricial homomórfica
     
    ResourceUsage initial_resources = get_resource_usage(); 
    auto start = std::chrono::high_resolution_clock::now();
    auto ciphertextResult = HEMatMult(ciphertext1, ciphertext2, matrixSize, false, false);
    auto end = std::chrono::high_resolution_clock::now();
    ResourceUsage final_resources = get_resource_usage();
    std::chrono::duration<double> duration = end - start;
    cpu_user = final_resources.user_time_msec - initial_resources.user_time_msec;
    cpu_system = final_resources.system_time_msec - initial_resources.system_time_msec;
    max_rss=final_resources.memory_kb - initial_resources.memory_kb;
    double time=duration.count();
  

    std::cout << "Matrix multiplication took " << duration.count() << " seconds" << std::endl;


    std::cout << "Ciphertext Result Level: " << ciphertextResult->GetLevel() << std::endl;
    // 7. Descifrar y mostrar resultados
    Plaintext ptResult;
    cc->Decrypt(keys.secretKey, ciphertextResult, &ptResult);
    ptResult->SetLength(totalElements);
    std::vector<double> result = ptResult->GetRealPackedValue();
    
    // 8. Imprimir resultado con precisión
    //std::cout << std::fixed << std::setprecision(4);
    //std::cout << "Resultado de la multiplicación matricial CKKS (4x4):" << std::endl;
   
    //for (size_t i = 0; i < matrixSize; ++i) {
      //  for (size_t j = 0; j < matrixSize; ++j) {
        //    std::cout << result[i * matrixSize + j] << "\t";
        //}
       // std::cout << std::endl;
    //}
    
   
parameters.SetRingDim(1 << RimgDim); // 32768 slots
    parameters.SetScalingModSize(dcrtBits);
    parameters.SetScalingTechnique(rescaleTech);
    parameters.SetFirstModSize(firstMod);
std::string rescaleTechStr = (rescaleTech == FIXEDAUTO) ? "FIXEDAUTO" : "FLEXIBLEAUTO";
int cantCPU= omp_get_max_threads();
// Función para guardar los resultados en un archivo CSV
saveResultsToCSV(file_results, dateResult, argnode, matrixSize, cantCPU, argbuildType, 
                  argBE4, argBE2, argOPENMP,  argOPENMPLIB, argNATIVEOPT, argNATIVE_SIZE,
                  argTCM, argHEXL, argNTL, argMATHBACKEND, multDepth, dcrtBits, batchSize, RimgDim,
                 rescaleTechStr, firstMod, time, max_rss, cpu_user, cpu_system, result);



     std::cout << "Ciphertext Result Depth: " << ciphertextResult->GetLevel() << std::endl;
  return 0;
}
