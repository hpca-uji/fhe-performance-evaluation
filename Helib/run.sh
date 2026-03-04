#!/bin/bash

#SBATCH --job-name=testrun_helib           # Job name
#SBATCH --partition=P2                     # Partition to run on
#SBATCH --nodelist=c02                     # Specific node to execute on
#SBATCH --output=output_cpp.log            # File to save output
#SBATCH --error=error_cpp.log              # File for errors
#SBATCH --nodes=1                          # Use 1 full node
#SBATCH --exclusive

# NTL::SetNumThreads(NTL::AvailableThreads());  // Uses all available threads
# cout << "NTL Threads: " << NTL::NumThreads(); << endl; 
# Add a line to verify you have more than one active thread:

# NTL::SetNumThreads(int n); // for example:
# NTL::SetNumThreads(4);     // use 4 threads

# int threads = NTL::AvailableThreads();
# std::cout << "Available threads: " << threads << std::endl;

# chmod +x script.sh
# Define number of tasks and CPUs for local and SLURM testing
NTASKS=${SLURM_NTASKS:-1}  # If not in SLURM, use 1 task
CPUS=${SLURM_CPUS_PER_TASK:-1} 

export PATH="$HOME/.local/bin:$PATH"
export LD_LIBRARY_PATH="$HOME/.local/lib:$LD_LIBRARY_PATH"

# Project path and build folder
project_path="$(pwd)"
build_path="$project_path/build"

matrix_quantity=(4 8 16 32 64)  
nodelist=$SLURMD_NODENAME  # Current node
# nodelist=c03
date_result="$(date +%Y%m%d)"

# Variable cleanup (just in case)
unset BUILD_TYPE array_size HEXL THREADS DEBUG m_value precision bits_modulus c_value

# Default Values
BUILD_TYPE=( "Release" "MinSizeRel") # compilation type
array_size=(4 8 16 32 64)           # Default matrix sizes
HEXL=("ON" "OFF")                   # Default is OFF. Can be ON/OFF. 
                                    # Used for low-level cores. Acceleration is evident in 
                                    # processors with Intel AVX512-IFMA52 instruction set.
THREADS=("OFF" "ON")                # Default is ON
DEBUG=("OFF" )                      # Default is OFF
m_value=32768                       # Polynomial degree
precision_value=30                  # Decimal precision
bits_modulus=358                    # Security level
c_value=6                           # Number of primes

NUMTHREADS=("low")

# List of source files
source_files=( "helib_ckksopenmp.cpp" ) 

for buildType in "${BUILD_TYPE[@]}"; do

   for argHexl in "${HEXL[@]}"; do
         
      for argThread in "${THREADS[@]}"; do
   
         for argDebug in "${DEBUG[@]}"; do
   
            for i in {1} ; do
                              
               # Execute the global compilation script
               bash "${project_path}/compile_all.sh" "${buildType}" "${argHexl}" "${argThread}" "${argDebug}" "${nodelist}" || exit                      
                              
               for i in {1..10} ; do
                                          
                  for source_file in "${source_files[@]}"; do
                     echo "Compiling with source file: $source_file"

                        for quantity in "${array_size[@]}"; do
            
                           cd $project_path || exit 1
                           rm -rf "$build_path"  # Remove previous build folder
                           mkdir -p "$build_path"
                           cd "$build_path" || exit 1
                           echo "Building in path: $build_path"
                           
                           # Run CMake
                           cmake -S "$project_path" -B "$build_path" -DCMAKE_PREFIX_PATH="$HOME/.local" -DSOURCE_FILE="$project_path/$source_file" || exit 1
                           
                           # Verify Makefile generation
                           if [ ! -f "Makefile" ]; then
                               echo "Error: Makefile not generated in $build_path"
                               echo "Directory contents:"
                               ls -la
                               exit 1
                           fi

                           # Compile using all available cores
                           make -j$(nproc)
                           
                           # Executable name
                           EXECUTABLE="./helib_project"

                           # Check if the executable uses OpenMP
                           if ldd "$EXECUTABLE" 2>/dev/null | grep -q "libgomp"; then
                                echo "OpenMP detected."
                           else
                                echo "OpenMP not detected. Running on a single thread."
                           fi

                           sleep 5

                           # Check if SLURM (srun) is available
                           if command -v srun &> /dev/null; then
                              srun ./helib_project "${nodelist}" "${quantity}" "${buildType}" "${argHexl}" "${argThread}" "${argDebug}" "${project_path}" "${date_result}" "${m_value}" "${precision_value}" "${bits_modulus}" "${c_value}" || exit
                           else
                              ./helib_project "${nodelist}" "${quantity}" "${buildType}" "${argHexl}" "${argThread}" "${argDebug}" "${project_path}" "${date_result}" "${m_value}" "${precision_value}" "${bits_modulus}" "${c_value}" || exit
                           fi

                           echo "HElib compiled and executed in $buildType mode"   
                        done                       
                    
                  done
               done
            done
         done
      done
   done
done

echo "Process completed for all source files."