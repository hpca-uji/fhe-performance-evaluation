#!/bin/bash

node="$1" #"c01"

THREADS=$(nproc)
CLANG_VERSION=17
BUILD_TYPE="$2" #"Release"
BE4="$3" #"ON"
BE2="$4" #"OFF"
OPENMP="$5" #"OFF"
NATIVEOPT="$6" #"OFF"
NATIVE_SIZE="$7" #"64"
TCM="$8" #"OFF"
HEXL="$9" #"ON"
project_path="${10}"
libInstall="${11}"
MATHBACKEND="${12}"
NTL="${13}"
delOpenFHE="true"
project_root="$(pwd)"
openfhe_src_path="$project_root/openfhe-development/src/pke/examples"
source_file="ckksOpenfheopenmp.cpp"
source_dir="$project_root/arrays"
gmpVers="6.2.1"
ntlVers="11.5.1"

# CMake configuration
CMAKE_VERSION="3.26.0"
CMAKE_DIR="$project_root/cmake-$CMAKE_VERSION-linux-x86_64"
CMAKE_BIN="$CMAKE_DIR/bin/cmake"
export PATH="$CMAKE_DIR/bin:$libInstall/bin:$PATH"

# Create installation directory
mkdir -p "$libInstall"
hexl=false

max_attempts=5
attempt=1

# Create subdirectories if they don't exist
mkdir -p "$libInstall"/{include,lib,bin,share}

cd $project_root || exit

# --- Cleanup GMP if it exists ---
if [ -f "$libInstall/lib/libgmp.a" ]; then
    echo "Cleaning up existing GMP installation..."
    rm -rf $libInstall/include/gmp* # Remove headers
    rm -rf $libInstall/lib/libgmp* # Remove libraries
fi

# --- Install Autoconf ---
cd $project_root || exit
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
        make -j$(nproc) VERBOSE=1 || { echo "[*]Compilation failed"; exit 1; }
        make install || { echo "[*]Installation failed"; exit 1; }
    )
else
    echo "autoconf already installed"
fi

# --- Install Libtool ---
cd $project_root || exit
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
        echo "Extracting libtool..."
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
        make -j$(nproc) VERBOSE=1 || { echo "[*]Compilation failed"; exit 1; }
        make install || { echo "[*]Installation failed"; exit 1; }
    )
else
    echo "libtool already installed"
fi

# --- Install Automake ---
cd "$project_root" || exit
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
        make -j$(nproc) VERBOSE=1 || { echo "[*]Compilation failed"; exit 1; }
        make install || { echo "[*]Installation failed"; exit 1; }
    )
else
    echo "automake already installed"
fi

# --- Install OpenFHE ---
cd "$project_root" || exit

if [ "$HEXL" = "OFF" ]; then
    if [ "$delOpenFHE" = "true" ]; then 
        echo "Removing existing OpenFHE installation"
        rm -rf "$libInstall/include/openfhe"
        rm -f $libInstall/lib/libOPENFHE*.{so*,a}
    fi

    # Check if OpenFHE libraries exist
    if ! compgen -G "$libInstall/lib/libOPENFHE*" > /dev/null; then
        if [ ! -d "openfhe-development" ]; then
            while [ ! -d "openfhe-development" ] && [ $attempt -le $max_attempts ]; do
                echo "Downloading OpenFHE (attempt $attempt)..."
                git clone --recursive https://github.com/openfheorg/openfhe-development.git  && {
                    echo "Download completed."
                    break 
                } || {
                    echo "Download error. Retrying in 2 seconds..."
                    ((attempt++))
                    sleep 2
                    rm -rf openfhe-development
                }
            done
            if [ ! -d "openfhe-development" ]; then
                echo "ERROR: Failed to clone OpenFHE after $max_attempts attempts."
                exit 1
            fi
        fi

        echo "Compiling OpenFHE..."
        (
            cd openfhe-development || { echo "[*]Failed cd openfhe-development"; exit 1; }
            rm -rf build 
            
            # Set compilers
            export CXX="$libInstall/bin/clang++"
            export CC="$libInstall/bin/clang"

            cmake -S . -B build \
                -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
                -DCMAKE_CXX_COMPILER=$libInstall/bin/clang++ \
                -DCMAKE_C_COMPILER=$libInstall/bin/clang \
                -DCMAKE_C_FLAGS='-fopenmp=libomp' \
                -DCMAKE_CXX_FLAGS='-fopenmp=libomp' \
                -DCMAKE_EXE_LINKER_FLAGS="-Wl,-rpath,$libInstall/lib -ldl -lpthread" \
                -DBUILD_UNITTESTS=OFF \
                -DBUILD_EXAMPLES=ON \
                -DWITH_BE4="$BE4" \
                -DWITH_BE2="$BE2" \
                -DWITH_OPENMP="$OPENMP" \
                -DWITH_NTL="$NTL" \
                -DMATHBACKEND="$MATHBACKEND" \
                -DWITH_NATIVEOPT="$NATIVEOPT" \
                -DNATIVE_SIZE=$NATIVE_SIZE \
                -DWITH_TCM="$TCM" \
                -DWITH_HEXL="$HEXL" \
                -DBUILD_STATIC=ON \
                -DBUILD_SHARED=OFF \
                -DBUILD_PYTHON=OFF \
                -DEXAMPLES=OFF \
                -DBUILD_BENCHMARKS=OFF || { echo "[*]CMake configuration failed"; exit 1; }
            
            echo "Building OpenFHE in $libInstall"

            # Build TCMalloc if enabled
            if [ "$TCM" = "ON" ]; then
                cd build
                make tcm -j$(nproc) || { echo "[*]TCMalloc compilation failed"; exit 1; }
                cd ..
            fi
            
            # Copy source file to examples directory if not present
            if [ ! -f "$openfhe_src_path/$source_file" ]; then
                cp "$source_file" "$openfhe_src_path/" && echo "File $source_file copied to $openfhe_src_path"
            else
                echo "File $source_file already exists in $openfhe_src_path"
            fi

            # Copy data directory if not present
            if [ ! -d "$openfhe_src_path/$source_dir" ]; then
                cp -r "$source_dir" "$openfhe_src_path/" && echo "Folder $source_dir copied to $openfhe_src_path"
            else
                echo "Folder $source_dir already exists in $openfhe_src_path"
            fi

            cmake --build build -j$(nproc)  || { echo "[*]OpenFHE compilation failed"; exit 1; }
        )
    else
        echo "OpenFHE already installed"
    fi

else
    # --- HEXL Specific Configuration ---
    cd "$project_root" || exit
    cd openfhe-configurator || exit
    if [ -d ./openfhe-staging ]; then
        printf "y\nn\ny\n" | scripts/configure.sh
    else
        printf "n\ny\n" | scripts/configure.sh
    fi
    
    set -x
    CMAKE_FLAGS="-DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
            -DCMAKE_CXX_COMPILER=$libInstall/bin/clang++ \
            -DCMAKE_C_COMPILER=$libInstall/bin/clang \
            -DCMAKE_C_FLAGS='-fopenmp=libomp' \
            -DCMAKE_CXX_FLAGS='-fopenmp=libomp' \
            -DBUILD_UNITTESTS=OFF \
            -DBUILD_EXAMPLES=ON \
            -DWITH_BE4="$BE4" \
            -DWITH_BE2="$BE2" \
            -DWITH_OPENMP="$OPENMP" \
            -DWITH_NTL="$NTL" \
            -DMATHBACKEND="$MATHBACKEND" \
            -DWITH_NATIVEOPT="$NATIVEOPT" \
            -DNATIVE_SIZE=64 \
            -DWITH_TCM=OFF \
            -DBUILD_STATIC=OFF \
            -DBUILD_SHARED=ON \
            -DBUILD_PYTHON=OFF \
            -DEXAMPLES=OFF \
            -DBUILD_BENCHMARKS=OFF" \
            ./scripts/build-openfhe-development.sh
    echo "✅ OpenFHE with internal HEXL compiled inside openfhe-configurator/openfhe-staging/openfhe-development"
    set +x
fi

# export LD_LIBRARY_PATH=$HOME/.local/OpenFhe/$node/lib:$LD_LIBRARY_PATH