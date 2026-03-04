#!/bin/bash

# export C_INCLUDE_PATH=~/.local/include
# export LIBRARY_PATH=~/.local/lib
# export LD_LIBRARY_PATH=~/.local/lib

argsType="$1"
argsHexl="$2"
argsHexlLib=""  
argsZlib="$3"
argsZstd="$4"
argsLibs="$5"
argsCXX17="$6"
argsIntrin="$7"
argsStaticC="$8"
argsGaussian="$9"
argsAlloc="${10}"
argsZstdMul="${11}"
argsOpen="${12}"
argsBranching="${13}"
project_path="${14}"
node="${15}"

libInstall="$HOME/.local/SEAL/$node"
hexlVers="1.2.5"
ntlVers="11.5.1"
check=true
remove=false
threads="on"
hexl=true
max_attempts=5
attempt=1

CLANG_VERSION=17
CMAKE_VERSION="3.26.0"
CMAKE_DIR="$project_path/cmake-$CMAKE_VERSION-linux-x86_64"
CMAKE_BIN="$CMAKE_DIR/bin/cmake"
export PATH="$CMAKE_DIR/bin:$libInstall/bin:$PATH"

cd "$project_path" || exit

# --- Install cpu_features ---
if [ ! -d "$libInstall/include/cpu_features" ]; then   
   if [ ! -d "cpu_features" ]; then
       while [ ! -d "cpu_features" ] && [ $attempt -le $max_attempts ]; do
        echo "Downloading cpu_features (attempt $attempt)..."
        git clone https://github.com/google/cpu_features.git && {
            echo "cpu_features download completed."
            break 
            } || {
            echo "Error downloading cpu_features. Retrying in 2 seconds..."
            ((attempt++))
            sleep 2
        }
        done

        if [ ! -d "cpu_features" ]; then
        echo "ERROR: Could not clone cpu_features after $max_attempts attempts."
        exit 1
        fi   
    fi
    echo "Compiling cpu_features..."
    (    
    cd cpu_features || exit
    cmake -DCMAKE_INSTALL_PREFIX="${libInstall}" .
    make -j$(nproc)
    make install
    )    
else
    echo "cpu_features already installed"
fi    

# --- Install Intel HEXL ---
cd "$project_path" || exit
if [[ $hexl == true ]]; then
   echo "Installing Hexl"
   if [ -d "${libInstall}/include/hexl" ]; then
      echo "Removing existing Hexl installation..."
      rm -rf ${libInstall}/include/hexl # Remove headers
      rm -rf ${libInstall}/lib/libhexl* # Remove libraries
   fi
   if [ ! -d "hexl" ]; then
          git clone https://github.com/intel/hexl --branch v1.2.5  
   fi

   cd hexl || exit
   mkdir -p build && cd build || exit
   cmake -S .. -B build -DCMAKE_INSTALL_PREFIX="${libInstall}" -DCpuFeatures_DIR="${libInstall}/lib/cmake/CpuFeatures"
   
   cmake --build build -j$(nproc)
   cmake --install build 
   cd ..
   if [[ $remove == "true" ]]; then
      rm -rf hexl
   fi
fi

# --- Install Autoconf ---
cd "$project_path" || exit
echo "Compiling autoconf in $libInstall"
if [ ! -f "$libInstall/bin/autoconf" ]; then
    if [ ! -d "autoconf-2.71" ]; then
        while [ ! -f "autoconf-2.71.tar.gz" ] && [ $attempt -le $max_attempts ]; do
        echo "Downloading autoconf (attempt $attempt)..."
        wget http://ftp.gnu.org/gnu/autoconf/autoconf-2.71.tar.gz  && {
        echo "Download completed."
        break 
        } || {
        echo "Download error. Retrying in 2 seconds..."
        ((attempt++))
        sleep 2
         }
        done
        tar -xzf autoconf-2.71.tar.gz
        if [ ! -d "autoconf-2.71" ]; then
         echo "ERROR: Failed to clone autoconf after $max_attempts attempts."
        exit 1
        fi
   fi

    echo "Compiling autoconf..."
    (
    cd autoconf-2.71 || { echo "[*]Failed cd autoconf-2.71"; exit 1; }
    ./configure --prefix="$libInstall" || { echo "[*]Configure failed"; exit 1; }
    make -j$(nproc) VERBOSE=1 || { echo "[*]Autoconf compilation failed"; exit 1; }
    make install || { echo "[*]Autoconf installation failed"; exit 1; }
    )
else
    echo "autoconf already installed"
fi

# --- Install Automake ---
cd "$project_path" || exit
if [ ! -f "$libInstall/bin/automake" ]; then
    if [ ! -d "automake-1.16.5" ]; then
        while [ ! -f "automake-1.16.5.tar.gz" ] && [ $attempt -le $max_attempts ]; do
        echo "Downloading automake (attempt $attempt)..."
        wget http://ftp.gnu.org/gnu/automake/automake-1.16.5.tar.gz  && {
        echo "Download completed."
        break 
        } || {
        echo "Download error. Retrying in 2 seconds..."
        ((attempt++))
        sleep 2
         }
        done
        tar -xzf automake-1.16.5.tar.gz
        if [ ! -d "automake-1.16.5" ]; then
         echo "ERROR: Failed to clone automake after $max_attempts attempts."
        exit 1
        fi
   fi

    echo "Compiling automake..."
    (
    cd automake-1.16.5 || { echo "[*]Failed cd automake-1.16.5"; exit 1; }
    ./configure --prefix="$libInstall" || { echo "[*]Configure failed"; exit 1; }
    make -j$(nproc) VERBOSE=1 || { echo "[*]Automake compilation failed"; exit 1; }
    make install || { echo "[*]Automake installation failed"; exit 1; }
    )
else
    echo "automake already installed"
fi

# --- Install Libtool ---
cd "$project_path" || exit
if [ ! -f "$libInstall/bin/libtool" ]; then
    if [ ! -d "libtool-2.4.7" ]; then
        while [ ! -f "libtool-2.4.7.tar.gz" ] && [ $attempt -le $max_attempts ]; do
        echo "Downloading libtool (attempt $attempt)..."
        wget http://ftp.gnu.org/gnu/libtool/libtool-2.4.7.tar.gz  && {
        echo "Download completed."
        break 
        } || {
        echo "Download error. Retrying in 2 seconds..."
        ((attempt++))
        sleep 2
         }
        done
        tar -xzf libtool-2.4.7.tar.gz
        if [ ! -d "libtool-2.4.7" ]; then
         echo "ERROR: Failed to clone libtool after $max_attempts attempts."
        exit 1
        fi
   fi

    echo "Compiling libtool..."
    (
    cd libtool-2.4.7 || { echo "[*]Failed cd libtool-2.4.7"; exit 1; }
    ./configure --prefix="$libInstall" || { echo "[*]Configure failed"; exit 1; }
    make -j$(nproc) VERBOSE=1 || { echo "[*]Libtool compilation failed"; exit 1; }
    make install || { echo "[*]Libtool installation failed"; exit 1; }
    )
else
    echo "libtool already installed"
fi

# --- Install CMake ---
cd "$project_path" || exit
if ! command -v cmake &> /dev/null || [[ "$(cmake --version | head -n1 | awk '{print $3}')" < "3.20.0" ]]; then
    if [ ! -d "cmake-3.26.0-linux-x86_64" ]; then
        while [ ! -f "cmake-$CMAKE_VERSION-linux-x86_64.tar.gz" ] && [ $attempt -le $max_attempts ]; do
        echo "Downloading cmake (attempt $attempt)..."
        wget "https://github.com/Kitware/CMake/releases/download/v$CMAKE_VERSION/cmake-$CMAKE_VERSION-linux-x86_64.tar.gz" || exit 1  && {
        echo "CMake download completed."
        break 
        } || {
        echo "Download error. Retrying in 2 seconds..."
        ((attempt++))
        sleep 2
         }
        done
        tar -xzf "cmake-$CMAKE_VERSION-linux-x86_64.tar.gz" 
        echo "Extraction successful"
        if [ ! -d "cmake-$CMAKE_VERSION-linux-x86_64" ]; then
            echo "ERROR: Failed to clone cmake after $max_attempts attempts."
            exit 1
        fi
    fi
    echo "Attempting to compile cmake..."
    (
        echo "Deleting cmake tarball..."
        rm "cmake-$CMAKE_VERSION-linux-x86_64.tar.gz" || { echo "[*]Failed to delete cmake tarball"; exit 1; }
    )
else
    echo "cmake-$CMAKE_VERSION-linux-x86_64 already installed"
fi
$CMAKE_BIN --version

# --- Install LLVM/Clang ---
cd "$project_path" || exit
if [ ! -f "$libInstall/bin/clang++" ]; then
    if [ ! -d "llvm-project-17.0.1.src" ]; then
        while [ ! -f "llvm-project-17.0.1.src.tar.xz" ] && [ $attempt -le $max_attempts ]; do
        echo "Downloading clang (attempt $attempt)..."
        wget https://github.com/llvm/llvm-project/releases/download/llvmorg-$CLANG_VERSION.0.1/llvm-project-$CLANG_VERSION.0.1.src.tar.xz  && {
        echo "Download completed."
        break 
        } || {
        echo "Download error. Retrying in 2 seconds..."
        ((attempt++))
        sleep 2
         }
        done
        tar -xf llvm-project-17.0.1.src.tar.xz
        if [ ! -d "llvm-project-17.0.1.src" ]; then
            echo "ERROR: Failed to clone LLVM after $max_attempts attempts."
            exit 1
        fi
        echo "Compiling clang..."
    fi

    echo "Compiling clang..."
    (
        cd llvm-project-17.0.1.src || { echo "[*]Failed cd llvm-project-17.0.1.src"; exit 1; }
        rm -rf build 
        mkdir build || { echo "[*]Failed mkdir"; exit 1; }
        cd build || { echo "[*]Failed cd build folder"; exit 1; }
        "$CMAKE_BIN" ../llvm \
            -G "Unix Makefiles" \
            -DCMAKE_BUILD_TYPE=Release \
            -DLLVM_ENABLE_PROJECTS="clang;lld;openmp" \
            -DCMAKE_INSTALL_PREFIX="${libInstall}" \
            -DLLVM_TARGETS_TO_BUILD="X86;AMDGPU" \
            -DLLVM_ENABLE_RTTI=ON \
            -DLLVM_ENABLE_EH=ON \
            -DLIBOMP_ENABLE_SHARED=OFF \
            -DCLANG_DEFAULT_LINKER="lld" || { echo "[*]Clang configuration failed"; exit 1; }
        echo "Compiling Clang in $libInstall"
        make -j$(nproc) VERBOSE=1 || { echo "[*]Clang compilation failed"; exit 1; }
        make install || { echo "[*]Clang installation failed"; exit 1; }
    )
else
    echo "Clang already installed"
fi

# --- Install Microsoft SEAL ---
if [[ -d "${libInstall}/include/SEAL-4.1" || -d "${project_path}/SEAL" ]]; then
   echo "Removing existing SEAL-4.1 installation..."
   rm -rf $libInstall/include/SEAL-4.1
   rm -rf $libInstall/lib/libseal*
   rm -rf $libInstall/lib/cmake/SEAL-4.1
   echo "Cleaning up local build folder..."
   rm -rf $project_path/build
fi

cd "$project_path" || exit
if [ ! -d "SEAL" ]; then
   echo "Downloading SEAL..."
   git clone --recursive https://github.com/microsoft/SEAL.git
    if [ $? -ne 0 ]; then
        echo "Error: Failed to clone SEAL."
        exit 1
    fi
    echo "SEAL cloned successfully"
fi

cd "$project_path/SEAL" || exit
cmake -S . -B build \
    -DCMAKE_INSTALL_PREFIX="${libInstall}" \
    -DCMAKE_PREFIX_PATH="${libInstall}" \
    -DCMAKE_BUILD_TYPE="${argsType}" \
    -DSEAL_USE_INTEL_HEXL="${argsHexl}" \
    -DSEAL_USE_ZLIB="${argsZlib}" \
    -DZSTD_MULTITHREAD_SUPPORT="ON" \
    -DSEAL_USE_ZSTD="${argsZstd}"  \
    -DZSTD_LEGACY_SUPPORT=0 \
    -DSEAL_USE_GAUSSIAN_NOISE="${argsGaussian}" \
    -DSEAL_USE_CXX17="${argsCXX17}" \
    -DSEAL_USE_INTRIN="${argsIntrin}" \
    -DSEAL_BUILD_STATIC_SEAL_C="${argsStaticC}"  \
    -DSEAL_USE_ALIGNED_ALLOC="${argsAlloc}" \
    -DBUILD_SHARED_LIBS="${argsLibs}" \
    -DSEAL_AVOID_BRANCHING="${argsBranching}"

cmake --build build -j$(nproc)
cmake --install build 

echo "Installed with type: ${argsType}"
echo "HEXL support: ${argsHexl}"
echo "Avoid branching: ${argsBranching}"
echo "Aligned alloc: ${argsAlloc}"
echo "Zstd multithread: ${argsZstdMul}"

cd ..