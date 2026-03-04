#!/bin/bash

#SBATCH --job-name=testrun_seal_mmult_16x16_float           # Job name
#SBATCH --partition=P2                                      # Partition for execution
#SBATCH --nodelist=c02                                      # Specific node to execute on
#SBATCH --output=output_cpp.log                             # Output log file
#SBATCH --error=error_cpp.log                               # Error log file
#SBATCH --nodes=1                                           # Use 1 full node
#SBATCH --exclusive

# chmod +x script.sh

# ============================================
# Detect number of available CPUs on the node
# ============================================
CPUS=$(lscpu | awk '/^CPU\(s\)/ {print $2}')
# export OMP_NUM_THREADS=$CPUS

project_path="$(pwd)"
nodelist=$SLURMD_NODENAME  # Current node name
# nodelist="c03"
libInstall="$HOME/.local/OpenFhe/$nodelist"
build_path="$project_path/build"

# Paths for different build configurations
build_pathNOHexl="$project_path/openfhe-development/build/bin/examples/pke/"
build_pathHexl="$project_path/openfhe-configurator/openfhe-staging/openfhe-development/build/bin/examples/pke"

mkdir -p "$libInstall"/{include,lib,bin,share}
matrix_quantity=("64")  

date_result="$(date +%Y%m%d)"
BUILD_TYPE=("Release") # "MinSizeRel"
BE4="ON"
BE2="ON"
MATHBACKEND=( "2" )
OPENMP=( "ON" )
NATIVEOPT=("ON")
NATIVE_SIZE=("64")
TCM="OFF"
HEXL=( "OFF" )
NTL=( "OFF" )

multDepth=4

CMAKE_VERSION="3.26.0"
CMAKE_DIR="$project_path/cmake-$CMAKE_VERSION-linux-x86_64"

export PATH="$CMAKE_DIR/bin:$libInstall/bin:$PATH"

# List of source files
source_files=( "ckksOpenfheopenmp.cpp" ) 

for argNATIVE_SIZE in "${NATIVE_SIZE[@]}"; do
    for argBUILD_TYPE in "${BUILD_TYPE[@]}"; do
        for argNTL in "${NTL[@]}"; do
            for argOPENMP in "${OPENMP[@]}"; do
                for argNATIVEOPT in "${NATIVEOPT[@]}"; do
                    for argMATHBACKEND in "${MATHBACKEND[@]}"; do
                        for argHEXL in "${HEXL[@]}"; do
                            cd "$project_path"    
                            
                            # Execute the specific OpenFHE compilation script
                            bash "${project_path}/compileOpenfhe.sh" "${nodelist}" "${argBUILD_TYPE}" "${BE4}" "${BE2}" "${argOPENMP}" "${argNATIVEOPT}" "${argNATIVE_SIZE}" "${TCM}" "${argHEXL}" "${project_path}" "${libInstall}" "${argMATHBACKEND}" "${argNTL}" || exit
                                          
                            for source_file in "${source_files[@]}"; do
                                    
                                echo "=== Active CMake ==="
                                which cmake
                                cmake --version
                                echo "===================="

                                echo "Compiling with source file: $source_file"
                                if [[ "$source_file" == "ckksOpenfheopenmp.cpp" ]]; then
                                    echo "Targeting ckksOpenfhe.cpp"
                                    argOPENMPLIB="OFF"
                                else
                                    argOPENMPLIB="ON"
                                fi

                                for quantity in "${matrix_quantity[@]}"; do
                                    for i in {1..1} ; do
                                        batchSize=$((quantity * quantity))
                                        
                                        export LD_LIBRARY_PATH=$libInstall/lib:$LD_LIBRARY_PATH                             
                                        
                                        # Navigate to the correct build folder based on HEXL status
                                        if [ "$argHEXL" = "OFF" ]; then
                                            cd "$build_pathNOHexl"
                                        else
                                            cd "$build_pathHexl"
                                        fi 

                                        EXECUTABLE="./openfhe"

                                        # Verify if the executable is linked against OpenMP
                                        if ldd "$EXECUTABLE" 2>/dev/null | grep -q "libgomp"; then
                                            echo "OpenMP detected. Using $CPUS threads."
                                        else
                                            echo "OpenMP not detected. Running on a single thread."
                                        fi

                                        # Execute using srun if available, otherwise run directly
                                        if command -v srun &> /dev/null; then
                                            srun ./ckksOpenfheopenmp "${nodelist}" "${quantity}" "${argBUILD_TYPE}" "${BE4}" "${BE2}" "${argOPENMP}" "${argOPENMPLIB}" "${argNATIVEOPT}" "${argNATIVE_SIZE}" "${TCM}" "${argHEXL}" "${argNTL}" "${argMATHBACKEND}" "${multDepth}" "${batchSize}" "${project_path}" "${date_result}" || exit
                                        else
                                            ./ckksOpenfheopenmp "${nodelist}" "${quantity}" "${argBUILD_TYPE}" "${BE4}" "${BE2}" "${argOPENMP}" "${argOPENMPLIB}" "${argNATIVEOPT}" "${argNATIVE_SIZE}" "${TCM}" "${argHEXL}" "${argNTL}" "${argMATHBACKEND}" "${multDepth}" "${batchSize}" "${project_path}" "${date_result}" || exit
                                        fi
                                        
                                        echo "OpenFHE compiled and executed for $argBUILD_TYPE" 
                                    done                  
                                done
                            done
                        done
                    done
                done
            done
        done
    done
done

echo "Process completed for all source files."