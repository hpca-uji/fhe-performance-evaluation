#!/bin/bash

# export C_INCLUDE_PATH=~/.local/include
# export LIBRARY_PATH=~/.local/lib
# export LD_LIBRARY_PATH=~/.local/lib

# project_path="/home/fespinoz/helib_project"
project_path="$(pwd)"

hexlVers="v1.2.5"
gmpVers="6.2.1"
ntlVers="11.5.1"
check="false"
remove_lib="false"
remove_folder="false"
threads="on"
hexl="true"
max_attempts=5
attempt=1

argbuildType="$1"
argHexl="$2"
argThread="$3"
argDebug="$4"
node="$5"
libInstall="$HOME/.local/HELIB/$node"

max_attempts=5
attempt=1
CLANG_VERSION=17
CMAKE_VERSION="3.26.0"
CMAKE_DIR="$project_path/cmake-$CMAKE_VERSION-linux-x86_64"
CMAKE_BIN="$CMAKE_DIR/bin/cmake"
export PATH="$CMAKE_DIR/bin:$libInstall/bin:$PATH"

# Create directory if it does not exist
mkdir -p "$libInstall"/{include,lib,bin,share}

cd $project_path

# --- Install cpu_features ---
if [ ! -d "$libInstall/include/cpu_features" ]; then   
    echo "cpu_features installed"
   if [ !  -d "cpu_features" ]; then
       while [ ! -d "cpu_features" ] && [ $attempt -le $max_attempts ]; do
        echo "Downloading cpu_features, attempt $attempt..."
        git clone https://github.com/google/cpu_features.git && {
            echo "Download of cpu_features completed."
            break  # Exit loop if successful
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
    echo "Compiling cpu_features"
    (    
    cd cpu_features|| exit
    cmake -DCMAKE_INSTALL_PREFIX="${libInstall}" .
    make -j$(nproc)
    make install
    )    
else
    echo "cpu_features already installed"
fi    

# --- Install Hexl ---
if [ "$argHexl" = "ON" ];then
   echo "Installing Hexl"
   
   if [ -d "$libInstall/include/hexl" ]; then
      echo "Deleting existing Hexl installation"
      rm -rf $libInstall/include/hexl # Remove headers
      rm -rf $libInstall/lib/libhexl* # Remove libraries
      rm -rf ~/.local/lib/cmake/hexl-1.2.5
   fi
    if [ ! -d "$libInstall/include/hexl" ]; then
        if [ ! -d "hexl" ]; then
            while [ ! -d "hexl" ] && [ $attempt -le $max_attempts ]; do
            echo "Downloading Hexl-$hexlVers.tar.xz, attempt $attempt..."
            git clone https://github.com/intel/hexl --branch $hexlVers && {
            echo "Download completed."
            break 
            } || {
            echo "Download error. Retrying in 2 seconds..."
            ((attempt++))
            sleep 2
             }
            done
   
            if [ ! -d "hexl" ]; then
             echo "ERROR: Could not clone Hexl after $max_attempts attempts."
            exit 1
            fi
        fi   
  
        echo "Compiling Hexl..."
        (
        cd hexl|| exit
        rm -rf build
        cmake -S . -B build -DCMAKE_INSTALL_PREFIX="${libInstall}" -DHEXL_DOCS=OFF -DHEXL_BENCHMARK=OFF -DHEXL_TESTING=OFF -DPACKAGE_BUILD=OFF -DHEXL_SHARED_LIB=OFF  -DCpuFeatures_DIR="${libInstall}/lib/cmake/CpuFeatures"  
        cmake --build build -j$(nproc)
        cmake --install build 
         )
        if [ "$remove" = "true" ]; then
        rm -rf hexl
        fi
    fi
else
   rm -rf $libInstall/include/hexl 
   rm -rf $libInstall/lib/libhexl* rm -rf ~/.local/lib/cmake/hexl-1.2.5
fi

# --- Install GMP ---
if [ ! -f "$libInstall/lib/libgmp.a" ]; then
    if [ ! -d "gmp-$gmpVers" ]; then
        echo "Installing GMP in $libInstall..."
        while [ ! -f "gmp-$gmpVers.tar.xz" ] && [ $attempt -le $max_attempts ]; do
            echo "Downloading gmp-$gmpVers.tar.xz, attempt $attempt..."
            wget https://gmplib.org/download/gmp/gmp-"$gmpVers".tar.xz && {
                echo "Download completed."
                tar -xf "gmp-$gmpVers.tar.xz"
                break 
                } || {
                echo "Download error. Retrying in 2 seconds..."
                ((attempt++))
                sleep 2
         }
        done
        if [ ! -f "gmp-$gmpVers.tar.xz" ]; then
            echo "ERROR: Could not download GMP after $max_attempts attempts."
            exit 1
        fi
    fi

    echo "Compiling GMP..."
    rm -rf "gmp-$gmpVers.tar.xz"
    (
        cd "gmp-$gmpVers" || exit 1
        make distclean
        ./configure --prefix="$libInstall"
        make -j$(nproc)       # Parallel compilation
        make install
    )
    echo "GMP installed successfully in $libInstall!"
fi

# --- Install NTL ---
if [ -f "$libInstall/lib/libntl.a" ]; then
    rm -rf $libInstall/include/NTL
    rm -rf $libInstall/share/doc/NTL
    rm -rf $libInstall/lib/libntl*
fi

if [ ! -f "$libInstall/lib/libntl.a" ]; then
    if [ ! -d "ntl-$ntlVers" ]; then
    echo "Installing NTL"
        while [ ! -f "ntl-$ntlVers.tar.gz" ] && [ $attempt -le $max_attempts ]; do
            echo "Downloading NTL-$ntlVers.tar.gz..."
            wget https://libntl.org/ntl-$ntlVers.tar.gz && {
                echo "Download completed."
                tar -xf ntl-$ntlVers.tar.gz
                break 
                } || {
                echo "Download error. Retrying in 2 seconds..."
                 ((attempt++))
                sleep 2
                }
        done
        if [ ! -f "ntl-$ntlVers.tar.gz" ]; then
            echo "ERROR: Could not download NTL after $max_attempts attempts."
         exit 1
        fi
    fi    

    echo "Compiling NTL..."
    if [[ $argThread == "${argThread^^}" ]]; then
    argThreads="${argThread,,}"
    fi

    rm -rf ntl-$ntlVers.tar.gz
    ( 
        make distclean
        cd ./ntl-$ntlVers/src || exit; 
        echo ./configure NTL_GMP_LIP=on NTL_THREADS=$argThread NTL_THREAD_BOOST=$argThread NTL_EXCEPTIONS=on  NTL_SAFE_VECTORS=off TUNE=generic PREFIX=$libInstall GMP_PREFIX=$libInstall ; \
        ./configure NTL_GMP_LIP=on SHARED=on NTL_THREADS=on NTL_THREAD_BOOST=on NTL_EXCEPTIONS=on  NTL_SAFE_VECTORS=off  PREFIX="${libInstall}" GMP_PREFIX="${libInstall}" ; \
       
        make -j$(nproc); 
        if [ "$check" != "false" ];then
             make check 
        fi
        make install; 
    )
    echo "NTL installed successfully in $libInstall!"
fi

# --- Install Autoconf ---
cd "$project_path" || exit
echo "Compiling autoconf in $libInstall"
if [ ! -f "$libInstall/bin/autoconf" ]; then
        if [ ! -d "autoconf-2.71" ]; then
            while [ ! -f "autoconf-2.71.tar.gz" ] && [ $attempt -le $max_attempts ]; do
            echo "Downloading autoconf, attempt $attempt..."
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
             echo "ERROR: Could not clone autoconf after $max_attempts attempts."
            exit 1
            fi
   fi

    echo "Compiling autoconf"
    (
    cd autoconf-2.71 || { echo "[*]Failed cd autoconf-2.71"; exit 1; }
   ./configure --prefix="$libInstall" || { echo "[*]Failed ./configure"; exit 1; }
    make -j$(nproc) VERBOSE=1 || { echo "[*]Failed to compile autoconf"; exit 1; }
    make install || { echo "[*]Failed to install autoconf"; exit 1; }
    )
else
    echo "autoconf already installed"
fi

# --- Install Automake ---
cd "$project_path" || exit
if [ ! -f "$libInstall/bin/automake" ]; then
        if [ ! -d "automake-1.16.5" ]; then
            while [ ! -f "automake-1.16.5.tar.gz" ] && [ $attempt -le $max_attempts ]; do
            echo "Downloading automake, attempt $attempt..."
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
             echo "ERROR: Could not clone automake after $max_attempts attempts."
            exit 1
            fi
   fi

    echo "Compiling automake"
    (
    cd automake-1.16.5 || { echo "[*]Failed cd automake-1.16.5"; exit 1; }
   ./configure --prefix="$libInstall" || { echo "[*]Failed ./configure"; exit 1; }
    make -j$(nproc) VERBOSE=1 || { echo "[*]Failed to compile automake"; exit 1; }
    make install || { echo "[*]Failed to install automake"; exit 1; }
    )
else
    echo "automake already installed"
fi

# --- Install Libtool ---
cd "$project_path" || exit
if [ ! -f "$libInstall/bin/libtool" ]; then
        if [ ! -d "libtool-2.4.7" ]; then
            while [ ! -f "libtool-2.4.7.tar.gz" ] && [ $attempt -le $max_attempts ]; do
            echo "Downloading libtool, attempt $attempt..."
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
             echo "ERROR: Could not clone libtool after $max_attempts attempts."
            exit 1
            fi
   fi

    echo "Compiling libtool"
    (
    cd libtool-2.4.7 || { echo "[*]Failed cd libtool-2.4.7"; exit 1; }
   ./configure --prefix="$libInstall" || { echo "[*]Failed ./configure"; exit 1; }
    make -j$(nproc) VERBOSE=1 || { echo "[*]Failed to compile libtool"; exit 1; }
    make install || { echo "[*]Failed to install libtool"; exit 1; }
    )
else
    echo "libtool already installed"
fi

# --- Install CMake ---
cd "$project_path" || exit
if ! command -v cmake &> /dev/null || [[ "$(cmake --version | head -n1 | awk '{print $3}')" < "3.20.0" ]]; then
        if [ ! -d "cmake-3.26.0-linux-x86_64" ]; then
            while [ ! -f "cmake-$CMAKE_VERSION-linux-x86_64.tar.gz" ] && [ $attempt -le $max_attempts ]; do
            echo "Downloading cmake, attempt $attempt..."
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
            echo "Extracted successfully"
            if [ ! -d "cmake-$CMAKE_VERSION-linux-x86_64" ]; then
             echo "ERROR: Could not clone cmake after $max_attempts attempts."
            exit 1
            fi
     fi
    echo "Attempting to compile cmake"
    echo "Compiling cmake"
    (
    echo "Delete cmake tarball"
    rm "cmake-$CMAKE_VERSION-linux-x86_64.tar.gz" || { echo "[*]Failed to delete cmake tarball"; exit 1; }
    )
else
    echo "cmake-$CMAKE_VERSION-linux-x86_64 already installed"
fi
$CMAKE_BIN --version

# --- Install Clang/LLVM ---
cd "$project_path" || exit
if [ ! -f "$libInstall/bin/clang++" ]; then
        if [ ! -d "llvm-project-17.0.1.src" ]; then
            while [ ! -f "llvm-project-17.0.1.src.tar.xz" ] && [ $attempt -le $max_attempts ]; do
            echo "Downloading clang, attempt $attempt..."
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
             echo "ERROR: Could not clone LLVM after $max_attempts attempts."
            exit 1
            fi
            echo "Compiling clang"
   fi

    echo "Compiling clang"
    (
    cd llvm-project-17.0.1.src || { echo "[*]Failed cd llvm-project-17.0.1.src"; exit 1; }
    rm -rf build  # Remove previous build
    mkdir build || { echo "[*]Failed mkdir"; exit 1; }
    cd build || { echo "[*]Failed cd build"; exit 1; }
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

# --- Install HElib ---
cd $project_path

if [ -d "$libInstall/include/helib" ]; then   
    echo "Deleting existing HElib installation"
    rm -rf $libInstall/include/helib
    rm -rf $libInstall/share/cmake/helib
    rm -rf $libInstall/lib/libhelib*
fi

if [ ! -d "HElib" ]; then
    while [ ! -d "HElib" ] && [ $attempt -le $max_attempts ]; do
        echo "Downloading HElib, attempt $attempt..."
        git clone https://github.com/homenc/HElib.git && {
            echo "Download completed."
            break 
            } || {
            echo "Download error. Retrying in 2 seconds..."
            ((attempt++))
            sleep 2
        }
    done

    if [ ! -d "HElib" ]; then
        echo "ERROR: Could not clone HElib after $max_attempts attempts."
        exit 1
    fi
fi

echo "Compiling HElib"
(
    cd HElib || exit
    rm -rf build
    mkdir build && cd build || exit

    cmake .. \
        -DGMP_DIR="${libInstall}" \
        -DNTL_DIR="${libInstall}" \
        -DCMAKE_BUILD_TYPE="${argbuildType}" \
        -DHELIB_DEBUG="${argDebug}" \
        -DCMAKE_INSTALL_PREFIX="${libInstall}" \
        -DPACKAGE_BUILD=OFF \
        -DBUILD_SHARED=OFF \
        -DENABLE_THREADS="${argThread}" \
        -DUSE_INTEL_HEXL="${argHexl}" \
        -DHEXL_DIR="${libInstall}/lib/cmake/hexl-1.2.5"

    make -j"$(nproc)"
    make install

    echo "Threads: ${argThread} | Hexl: ${argHexl}"
    sleep 2
)