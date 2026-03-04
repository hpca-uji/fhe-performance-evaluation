#!/bin/bash

#SBATCH --job-name=test_seal           # Job name
#SBATCH --partition=P2                 # Partition for execution
#SBATCH --nodelist=c03                 # Specific node to execute on
#SBATCH --output=output_cpp.log        # File to save standard output
#SBATCH --error=error_cpp.log          # File to save errors
#SBATCH --nodes=1                      # Use 1 complete node
#SBATCH --exclusive

# chmod +x script.sh

# ============================================
# Detect number of available CPUs on the node
# ============================================
CPUS=$(lscpu | awk '/^CPU\(s\)/ {print $2}')
export OMP_NUM_THREADS=$CPUS

echo "🔹 Reserved Node: $SLURM_NODELIST"
echo "🔹 CPUs detected on node: $CPUS"
echo "🔹 OpenMP will use $OMP_NUM_THREADS threads"

project_path="$(pwd)"
build_path="$project_path/build"

nodelist=$SLURMD_NODENAME  # Current node
date_result="$(date +%Y%m%d)"
libInstall="$HOME/.local/SEAL/${nodelist}"

# Create directory if it doesn't exist
mkdir -p "$libInstall"/{include,lib,bin,share}

matrix_quantity=(4 8 16 32 64 )  
argsType=( "Release" "MinSizeRel") # Default is Release. Can be Debug, RelWithDebInfo, MinSizeRel
argsBench=""   # Default is OFF. Set to ON/OFF to compare different SEAL configurations

argsDeps=""    # Default is ON. Set to ON/OFF to download and build optional dependencies
argsHexl=("ON" "OFF")    # Default is OFF. Intel HEXL acceleration for AVX512-IFMA52 instruction sets.
argsHexlLib=( "OFF")

argsZlib=("ON")    # Default is ON (Compression support)
argsZstd=("ON")    # Default is ON. If both Zlib and Zstd are ON, SEAL prefers Zstd.

argsLibs=("OFF")   # Default is OFF. Set to ON to build shared library instead of static.
argsCXX17=("ON")   # Default is ON. Builds Microsoft SEAL as C++17 for performance impact.

argsIntrin=("ON" "OFF")  # Default is ON. Uses intrinsic processor instructions for crypto ops.
argsStaticC=("OFF" )     # Set to ON to build SEAL-C as a static library.  

argsGaussian=("OFF" "ON") # Default is OFF. ON uses constant-time rounded Gaussian for error distribution.
argsAlloc=("OFF" "ON")    # Set to ON to use 64-byte aligned memory allocations.
argsZstdMul=("ON")
argsOpen=("OFF")
argsBranching=("OFF" "ON" )

bitSize="{60,59,59,59,59}" 
poly_modulus_degree=16384
exponential_scale=30

CMAKE_VERSION="3.26.0"
CMAKE_DIR="$project_path/cmake-$CMAKE_VERSION-linux-x86_64"

export PATH="$CMAKE_DIR/bin:$libInstall/bin:$PATH"

# List of source files
source_files=( "seal_ckks.cpp") 

counter=0
start_from=1

for buildType in "${argsType[@]}"; do
   for argHexl in "${argsHexl[@]}"; do
      for argZlib in "${argsZlib[@]}"; do
         for argZstd in "${argsZstd[@]}"; do
            for argLibs in "${argsLibs[@]}"; do
               for argCXX17 in "${argsCXX17[@]}"; do
                  for argIntrin in "${argsIntrin[@]}"; do
                     for argStaticC in "${argsStaticC[@]}"; do
                        for argGaussian in "${argsGaussian[@]}"; do
                           for argAlloc in "${argsAlloc[@]}"; do
                              for argZstdMul in "${argsZstdMul[@]}"; do
                                  for argOpen in "${argsOpen[@]}"; do
                                    for argBranching in "${argsBranching[@]}"; do
                                       for i in {1} ; do

                                          # Run the specialized SEAL compilation script
                                          bash "${project_path}/compileseal.sh" "${buildType}" "${argHexl}" "${argZlib}" "${argZstd}" "${argLibs}" "${argCXX17}" "${argIntrin}" "${argStaticC}" "${argGaussian}" "${argAlloc}" "${argZstdMul}" "${argOpen}" "${argBranching}" "${project_path}" "${nodelist}" || exit
                              
                                          for i in {1..10} ; do
                                             for source_file in "${source_files[@]}"; do
                                                echo "Compiling with source file: $source_file"
                                                if [[ "$source_file" == "seal_ckks.cpp" ]]; then
                                                    echo "Processing seal_ckks.cpp"
                                                    argOPENMPLIB="OFF"
                                                else
                                                    argOPENMPLIB="ON"
                                                fi

                                                for quantity in "${matrix_quantity[@]}"; do
                                                   
                                                   # Logic to resume tests from start_from
                                                   counter=$((counter + 1))
                                                   if [ "$counter" -lt "$start_from" ]; then
                                                       continue
                                                   fi
            
                                                   cd "$project_path" || exit
                                                   cmake -S "$project_path" -B "$project_path/build" -DCMAKE_PREFIX_PATH="${libInstall}" -DSOURCE_FILE="$project_path/$source_file"
                                                   cmake --build "$build_path" -j$(nproc)

                                                   cd "$build_path" || exit
                                                   
                                                   EXECUTABLE="./seal_project"

                                                   # Verify if the executable is using OpenMP
                                                   if ldd "$EXECUTABLE" 2>/dev/null | grep -q "libgomp"; then
                                                       echo "OpenMP detected. Using $CPUS threads."
                                                       export OMP_NUM_THREADS=$(nproc)
                                                   else
                                                       echo "OpenMP not detected. Executing on a single thread."
                                                   fi

                                                   # Run with srun if available
                                                   if command -v srun &> /dev/null; then
                                                       srun ./seal_project "${nodelist}" "${quantity}" "${buildType}" "${argHexl}" "${argZlib}" "${argZstd}" "${argLibs}" "${argCXX17}" "${argIntrin}" "${argStaticC}" "${argGaussian}" "${argAlloc}" "${argBranching}" "${project_path}" "${date_result}" "${bitSize}" "${poly_modulus_degree}" "${exponential_scale}" "${argOPENMPLIB}" || exit
                                                   else
                                                       ./seal_project "${nodelist}" "${quantity}" "${buildType}" "${argHexl}" "${argZlib}" "${argZstd}" "${argLibs}" "${argCXX17}" "${argIntrin}" "${argStaticC}" "${argGaussian}" "${argAlloc}" "${argBranching}" "${project_path}" "${date_result}" "${bitSize}" "${poly_modulus_degree}" "${exponential_scale}" "${argOPENMPLIB}" || exit
                                                   fi

                                                   echo "SEAL compiled and executed for $buildType" 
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
                  done
               done
            done
         done
      done
   done
done

echo "Process completed for all source files."