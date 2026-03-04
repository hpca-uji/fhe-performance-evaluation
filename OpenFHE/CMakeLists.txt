cmake_minimum_required(VERSION 3.22)
project(OpenFHE_Static_Demo)

# Estándar C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


execute_process(COMMAND hostname OUTPUT_VARIABLE NODE_HOSTNAME)
string(STRIP "${NODE_HOSTNAME}" NODE_ID)

#set(NODE_ID "c03")
# Ruta de instalación de OpenFHE en modo estático
# Puedes sobreescribir esta variable al invocar cmake: -DOPENFHE_ROOT=/ruta
set(OPENFHE_ROOT "$ENV{HOME}/.local/OpenFhe/${NODE_ID}")

# Añade estas líneas a tu CMakeLists.txt
set(HEXL_ROOT "${OPENFHE_ROOT}")
set(CPU_FEATURES_ROOT "${OPENFHE_ROOT}")
# --- CRÍTICO: Asegurarse de que CMake use tu clang++ instalado ---
# Define la ruta a tu compilador clang++ personalizado
set(CLANG_CXX_COMPILER "${OPENFHE_ROOT}/bin/clang++")
set(CLANG_C_COMPILER "${OPENFHE_ROOT}/bin/clang")


# Incluir cabeceras
include_directories(
    "${OPENFHE_ROOT}/include"
    "${OPENFHE_ROOT}/include/openfhe"
    "${OPENFHE_ROOT}/include/openfhe/pke"
    "${OPENFHE_ROOT}/include/openfhe/core"
    "${OPENFHE_ROOT}/include/openfhe/be4"
    "${OPENFHE_ROOT}/include/openfhe/hexl"
    "${OPENFHE_ROOT}/include/openfhe/binfhe"
    "${HEXL_ROOT}/include"
    "${CPU_FEATURES_ROOT}/lib"    
   
)



# Encontrar bibliotecas estáticas
find_library(OPENFHE_CORE_LIB libOPENFHEcore_static.a PATHS "${OPENFHE_ROOT}/lib" REQUIRED)
find_library(OPENFHE_PKE_LIB libOPENFHEpke_static.a PATHS "${OPENFHE_ROOT}/lib" REQUIRED)
find_library(OPENFHE_BINFHE_LIB libOPENFHEbinfhe_static.a PATHS "${OPENFHE_ROOT}/lib" REQUIRED)
find_library(OPENFHE_BE4_LIB libOPENFHEbe4_static.a PATHS "${OPENFHE_ROOT}/lib")




    
# --- HEXL opcional ---
option(WITH_HEXL "Compilar con Intel HEXL" OFF)

if(WITH_HEXL)
    find_library(HEXL_LIB hexl PATHS "${HEXL_ROOT}/lib" REQUIRED)
    if(NOT HEXL_LIB)
        message(FATAL_ERROR "HEXL no encontrado en ${HEXL_ROOT}/lib")
    else()
        message(STATUS "HEXL encontrado: ${HEXL_LIB}")
    endif()
endif()

find_library(CPU_FEATURES_LIB cpu_features PATHS "${CPU_FEATURES_ROOT}/lib" REQUIRED)
if(NOT CPU_FEATURES_LIB)
    message(FATAL_ERROR "cpu_features no encontrado en ${OPENFHE_ROOT}/lib")
else()
    message(STATUS "cpu_features encontrado: ${CPU_FEATURES_LIB}")
endif() 

# Buscar OpenMP
find_package(OpenMP REQUIRED)



# Variable para definir el archivo fuente (pasada dinámicamente)
set(SOURCE_FILE "" CACHE STRING "Archivo fuente a compilar")
message(STATUS "Compilando con archivo fuente: ${SOURCE_FILE}")

# Ejecutable
add_executable(openfhe ${SOURCE_FILE})



# *** AÑADE ESTAS LÍNEAS PARA OPENMP ***
#find_package(OpenMP REQUIRED)
#if (OPENMP_FOUND)
#    message(STATUS "OpenMP encontrado. Incluyendo bibliotecas: ${OpenMP_LIBRARIES}")
    # También puedes añadir las banderas del compilador si tu código usa OpenMP directamente
#    target_compile_options(openfhe PUBLIC ${OpenMP_CXX_FLAGS})
#else()
#    message(FATAL_ERROR "OpenMP no encontrado, pero es requerido por OpenFHE.")
#endif()
# ***********************************

# Habilitar OpenMP
if(OpenMP_CXX_FOUND)
    message(STATUS "OpenMP detectado, habilitando...")
    target_link_libraries(openfhe PRIVATE OpenMP::OpenMP_CXX)
endif()



#target_compile_options(openfhe_demo PRIVATE -fopenmp=libomp)
# Enlazar manualmente las bibliotecas estáticas y dependencias estándar
# Enlace estático completo
target_link_libraries(openfhe PRIVATE
    ${OPENFHE_PKE_LIB}
    ${OPENFHE_CORE_LIB}
    ${OPENFHE_BINFHE_LIB}
    #${OPENFHE_BE4_LIB}
    $<$<BOOL:${OPENFHE_BE4_LIB}>:${OPENFHE_BE4_LIB}>
 #    ${OpenMP_LIBRARIES}
    ${OPENFHE_ROOT}/lib/libomp.a
    #/home/fespinoz/.local/OpenFhe/${NODE_ID}/lib/libomp.a
    # ¡CRÍTICO!: Añade la biblioteca de matemáticas aquí
   # "/home/fespinoz/.local/OpenFhe/${NODE_ID}/lib/libOPENFHEmath_static.a"
    #${HEXL_LIBRARY}
    #${CPU_FEATURES_LIB}
   #  ${HEXL_LIB}
     ${CPU_FEATURES_LIB}
    pthread
    dl       # Añadir si usas carga dinámica
    stdc++fs # Para C++17 filesystem si es necesario
     
)

# HEXL solo si está activado
if(WITH_HEXL)
    target_link_libraries(openfhe PRIVATE ${HEXL_LIB})
endif()
