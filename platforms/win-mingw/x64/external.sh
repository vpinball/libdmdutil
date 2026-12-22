#!/bin/bash

set -e

source ./platforms/config.sh

echo "Building libraries..."
if [ "${ENABLE_PIN2DMD}" != "OFF" ] || [ "${ENABLE_PINDMD2}" != "OFF" ]; then
   echo "  LIBUSB_SHA: ${LIBUSB_SHA}"
fi
echo "  LIBZEDMD_SHA: ${LIBZEDMD_SHA}"
if [ "${ENABLE_SERUM}" != "OFF" ]; then
   echo "  LIBSERUM_SHA: ${LIBSERUM_SHA}"
fi
if [ "${ENABLE_PUP}" != "OFF" ]; then
   echo "  LIBPUPDMD_SHA: ${LIBPUPDMD_SHA}"
fi
if [ "${ENABLE_VNI}" != "OFF" ]; then
   echo "  LIBVNI_SHA: ${LIBVNI_SHA}"
fi
echo ""

NUM_PROCS=$(nproc)

rm -rf external
mkdir external
cd external

if [ "${ENABLE_PIN2DMD}" != "OFF" ] || [ "${ENABLE_PINDMD2}" != "OFF" ]; then
#
# build libusb and copy to third-party
#

curl -sL https://github.com/libusb/libusb/archive/${LIBUSB_SHA}.tar.gz -o libusb-${LIBUSB_SHA}.tar.gz
tar xzf libusb-${LIBUSB_SHA}.tar.gz
mv libusb-${LIBUSB_SHA} libusb
cd libusb
sed -i.bak 's/libusb-1\.0/libusb64-1.0/g' libusb/Makefile.am
sed -i.bak 's/libusb_1_0/libusb64_1_0/g' libusb/Makefile.am
mv libusb/libusb-1.0.def libusb/libusb64-1.0.def
mv libusb/libusb-1.0.rc libusb/libusb64-1.0.rc
sed -i.bak 's/libusb-1\.0/libusb64-1.0/g' libusb/libusb64-1.0.def
sed -i.bak 's/libusb-1\.0/libusb64-1.0/g' libusb/libusb64-1.0.rc
./autogen.sh
./configure \
   --enable-shared
make -j${NUM_PROCS}
mkdir -p ../../third-party/include/libusb-1.0
cp libusb/libusb.h ../../third-party/include/libusb-1.0
cp libusb/.libs/libusb64-1.0.dll.a ../../third-party/build-libs/win-mingw/x64/
cp libusb/.libs/libusb64-1.0.dll ../../third-party/runtime-libs/win-mingw/x64/
cd ..
fi

#
# build libzedmd and copy to external
#

curl -sL https://github.com/PPUC/libzedmd/archive/${LIBZEDMD_SHA}.tar.gz -o libzedmd-${LIBZEDMD_SHA}.tar.gz
tar xzf libzedmd-${LIBZEDMD_SHA}.tar.gz
mv libzedmd-${LIBZEDMD_SHA} libzedmd
cd libzedmd
BUILD_TYPE=${BUILD_TYPE} platforms/win-mingw/x64/external.sh
cmake \
   -DCMAKE_BUILD_TYPE=${BUILD_TYPE} \
   -DPLATFORM=win-mingw \
   -DARCH=x64 \
   -DBUILD_SHARED=ON \
   -DBUILD_STATIC=OFF \
   -B build
cmake --build build -- -j${NUM_PROCS}
cp src/ZeDMD.h src/ZeDMDLightPacket.h ../../third-party/include/
cp third-party/include/cargs.h ../../third-party/include/
cp -r third-party/include/komihash ../../third-party/include/
cp -r third-party/include/sockpp ../../third-party/include/
cp third-party/include/FrameUtil.h ../../third-party/include/
cp third-party/include/libserialport.h ../../third-party/include/
cp third-party/build-libs/win-mingw/x64/libcargs64.dll.a ../../third-party/build-libs/win-mingw/x64/
cp third-party/runtime-libs/win-mingw/x64/libcargs64.dll ../../third-party/runtime-libs/win-mingw/x64/
cp third-party/build-libs/win-mingw/x64/libserialport64.dll.a ../../third-party/build-libs/win-mingw/x64/
cp third-party/runtime-libs/win-mingw/x64/libserialport64-0.dll ../../third-party/runtime-libs/win-mingw/x64/
cp third-party/build-libs/win-mingw/x64/libsockpp64.dll.a ../../third-party/build-libs/win-mingw/x64/
cp third-party/runtime-libs/win-mingw/x64/libsockpp64.dll ../../third-party/runtime-libs/win-mingw/x64/
cp build/zedmd64.dll.a ../../third-party/build-libs/win-mingw/x64/
cp build/zedmd64.dll ../../third-party/runtime-libs/win-mingw/x64/
cp -r test ../../
cd ..

if [ "${ENABLE_SERUM}" != "OFF" ]; then
#
# build libserum and copy to external
#

curl -sL https://github.com/PPUC/libserum/archive/${LIBSERUM_SHA}.tar.gz -o libserum-${LIBSERUM_SHA}.tar.gz
tar xzf libserum-${LIBSERUM_SHA}.tar.gz
mv libserum-${LIBSERUM_SHA} libserum
cd libserum
./platforms/win-mingw/x64/external.sh
cmake \
   -DCMAKE_BUILD_TYPE=${BUILD_TYPE} \
   -DPLATFORM=win-mingw \
   -DARCH=x64 \
   -DBUILD_SHARED=ON \
   -DBUILD_STATIC=OFF \
   -B build
cmake --build build -- -j${NUM_PROCS}
cp -r third-party/include/lz4 ../../third-party/include/
cp src/LZ4Stream.h ../../third-party/include/
cp src/SceneGenerator.h ../../third-party/include/
cp src/serum.h ../../third-party/include/
cp src/TimeUtils.h ../../third-party/include/
cp src/serum-decode.h ../../third-party/include/
cp build/serum64.dll.a ../../third-party/build-libs/win-mingw/x64/
cp build/serum64.dll ../../third-party/runtime-libs/win-mingw/x64/
cd ..
fi

if [ "${ENABLE_PUP}" != "OFF" ]; then
#
# build libpupdmd and copy to external
#

curl -sL https://github.com/PPUC/libpupdmd/archive/${LIBPUPDMD_SHA}.tar.gz -o libpupdmd-${LIBPUPDMD_SHA}.tar.gz
tar xzf libpupdmd-${LIBPUPDMD_SHA}.tar.gz
mv libpupdmd-${LIBPUPDMD_SHA} libpupdmd
cd libpupdmd
cmake \
   -DCMAKE_BUILD_TYPE=${BUILD_TYPE} \
   -DPLATFORM=win-mingw \
   -DARCH=x64 \
   -DBUILD_SHARED=ON \
   -DBUILD_STATIC=OFF \
   -B build
cmake --build build -- -j${NUM_PROCS}
cp src/pupdmd.h ../../third-party/include/
cp build/pupdmd64.dll.a ../../third-party/build-libs/win-mingw/x64/
cp build/pupdmd64.dll ../../third-party/runtime-libs/win-mingw/x64/
cd ..
fi

if [ "${ENABLE_VNI}" != "OFF" ]; then
#
# build libvni and copy to external
#

curl -sL https://github.com/PPUC/libvni/archive/${LIBVNI_SHA}.tar.gz -o libvni-${LIBVNI_SHA}.tar.gz
tar xzf libvni-${LIBVNI_SHA}.tar.gz
mv libvni-${LIBVNI_SHA} libvni
cd libvni
platforms/win-mingw/x64/external.sh
cmake \
   -DCMAKE_BUILD_TYPE=${BUILD_TYPE} \
   -DPLATFORM=win-mingw \
   -DARCH=x64 \
   -DBUILD_SHARED=ON \
   -DBUILD_STATIC=OFF \
   -B build
cmake --build build -- -j${NUM_PROCS}
cp src/vni.h ../../third-party/include/
cp build/vni64.dll.a ../../third-party/build-libs/win-mingw/x64/
cp build/vni64.dll ../../third-party/runtime-libs/win-mingw/x64/
cd ..
fi

#
# copy UCRT64 runtime DLLs
#

UCRT64_BIN="${MINGW_PREFIX}/bin"

cp "${UCRT64_BIN}/libgcc_s_seh-1.dll" ../third-party/runtime-libs/win-mingw/x64/
cp "${UCRT64_BIN}/libstdc++-6.dll" ../third-party/runtime-libs/win-mingw/x64/
cp "${UCRT64_BIN}/libwinpthread-1.dll" ../third-party/runtime-libs/win-mingw/x64/
