cmake_minimum_required(VERSION 3.15)
project(seal_project)

# Configurar estándar de C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


#set(NODE_ID "c00")

execute_process(COMMAND hostname OUTPUT_VARIABLE NODE_HOSTNAME)
string(STRIP "${NODE_HOSTNAME}" NODE_ID)

#set(LIB_INSTALL_DIR "$ENV{HOME}/.local/${NODE_ID}")

# Configuración específica por nodo
#set(NODE_ID "c01")  # Ajusta según tu nodo
set(LIB_INSTALL_DIR "$ENV{HOME}/.local/SEAL/${NODE_ID}")

# Configurar la ruta exacta donde se instaló HEXL
#set(HEXL_DIR "$ENV{HOME}/.local/SEAL/c01/lib/cmake/hexl-1.2.5")


# Configurar rutas de búsqueda para paquetes
list(APPEND CMAKE_PREFIX_PATH "${LIB_INSTALL_DIR}")
list(APPEND CMAKE_MODULE_PATH "${LIB_INSTALL_DIR}/lib/cmake")




# Buscar paquetes con prioridad en la ruta del nodo
find_package(SEAL 4.1 REQUIRED
    PATHS "${LIB_INSTALL_DIR}/lib/cmake/SEAL-4.1"
    NO_DEFAULT_PATH)

#find_package(CpuFeatures REQUIRED
#    PATHS "${LIB_INSTALL_DIR}/lib/cmake"
#    NO_DEFAULT_PATH)
    
#find_package(CpuFeatures REQUIRED
#    PATHS "${LIB_INSTALL_DIR}/share/cmake/SEAL-4.1"
#3    NO_DEFAULT_PATH)

find_package(CpuFeatures REQUIRED
    PATHS "${LIB_INSTALL_DIR}/lib/cmake/CpuFeatures"
    NO_DEFAULT_PATH)

find_package(HEXL 1.2.5 REQUIRED
    PATHS "${LIB_INSTALL_DIR}/lib/cmake/hexl-1.2.5"
    NO_DEFAULT_PATH)
# Buscar OpenMP
find_package(OpenMP REQUIRED)

# Configurar directorios de bibliotecas
#target_link_directories(seal_project PRIVATE
#    "${LIB_INSTALL_DIR}/lib"
#)







# Variable para definir el archivo fuente

set(SOURCE_FILE "" CACHE STRING "Archivo fuente a compilar")
if(NOT SOURCE_FILE)
    message(FATAL_ERROR "Debe especificar SOURCE_FILE con -DSOURCE_FILE=archivo.cpp")
endif()



message(STATUS "Compilando con archivo fuente: ${SOURCE_FILE}")

# Crear el ejecutable
add_executable(seal_project ${SOURCE_FILE})

# Habilitar OpenMP
if(OpenMP_CXX_FOUND)
    message(STATUS "OpenMP detectado, habilitando...")
    target_link_libraries(seal_project PRIVATE OpenMP::OpenMP_CXX)
endif()

# Vincular bibliotecas
target_link_libraries(seal_project PRIVATE
    SEAL::seal
    CpuFeatures::cpu_features
    HEXL::hexl
     #${LIB_INSTALL_DIR}/lib/libomp.a
   # /home/fespinoz/.local/SEAL/${NODE_ID}/lib/libomp.a
)




