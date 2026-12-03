# PERSONAL_IMPLEMENTATION
# Author: Stella Park
# Purpose: Ubuntu 18.04 image that builds OpenCV 3.2.0 with contrib, Pangolin, Boost 1.80.0 and then
#   ORB-SLAM3 through build.sh (with easy_profiler).
# Limitation: Not rebuilt in 2026. Pangolin is cloned without a pinned version and sources are
#   downloaded at build time, so the image may no longer build as written.
# Provenance: User-confirmed (P3 Docker, dependency and build work is the author's own work).
# 2026 portfolio annotation (not part of the 2023 source).
FROM ubuntu:18.04
WORKDIR /

RUN rm /bin/sh && ln -s /bin/bash /bin/sh

RUN apt update -y

RUN apt-get update && apt-get install build-essential cmake --no-install-recommends -y
RUN apt-get install git -y

#OPENCV
#purge
RUN apt purge libopencv* python-opencv
RUN apt autoremove
RUN apt update && apt upgrade
#dependencies
#window
RUN apt install libgtk2.0-dev -y
#openGL
RUN apt install mesa-utils libgl1-mesa-dri libgtkgl2.0-dev libgtkglext1-dev -y
#src download
#opencv src
RUN git clone https://github.com/opencv/opencv
WORKDIR opencv
RUN git checkout 3.2.0
#opencv contrib(extra modules)
RUN cd .. && git clone https://github.com/opencv/opencv_contrib
WORKDIR /opencv_contrib
RUN git checkout 3.2.0
#build
RUN mkdir /opencv/build
WORKDIR /opencv/build
RUN cmake -DCMAKE_BUILD_TYPE=RELEASE \
		 -DCMAKE_INSTALL_PREFIX=/usr/local \
		 -DWITH_TBB=OFF \
		 -DWITH_IPP=OFF \
		 -DWITH_1394=OFF \
		 -DBUILD_WITH_DEBUG_INFO=OFF \
		 -DWITH_QT=OFF \
		 -DWITH_GTK=ON \
		 -DWITH_OPENGL=ON \
		 -DOPENCV_EXTRA_MODULES_PATH=../../opencv_contrib/modules \
		 -DWITH_V4L=ON \
		 -DWITH_FFMPEG=ON \
		 -DWITH_XINE=ON \
		 -DBUILD_NEW_PYTHON_SUPPORT=ON \
		 -DOPENCV_GENERATE_PKGCONFIG=ON ../
RUN make -j2
RUN make install
#verification
RUN pkg-config --modversion opencv

COPY ./ORB_SLAM3/ /ORB_SLAM3/
RUN ls /ORB_SLAM3

RUN apt install -y libeigen3-dev

WORKDIR /ORB_SLAM3/Thirdparty
Run git clone https://github.com/stevenlovegrove/Pangolin.git
RUN apt install -y libglew-dev
RUN cd Pangolin && mkdir build
WORKDIR Pangolin/build
RUN cmake ../
RUN make -j2
RUN make install

#OTHER DEPENDENCIES
WORKDIR /ORB_SLAM3
RUN ps && ls
WORKDIR Thirdparty/DBoW2
RUN apt install libpython2.7-dev -y
RUN apt install libssl-dev -y
RUN mkdir libboost
WORKDIR libboost
RUN apt install wget tar -y
RUN wget https://boostorg.jfrog.io/artifactory/main/release/1.80.0/source/boost_1_80_0.tar.bz2 \
&& tar --bzip2 -xf boost_1_80_0.tar.bz2 && rm -rf boost_1_80_0.tar.bz2
WORKDIR boost_1_80_0
RUN ./bootstrap.sh
RUN ./b2
RUN ./b2 install
#check path
RUN ls /usr/local/lib
RUN ls /usr/local/include

RUN apt-get -y install qt5-default
COPY ./build.sh /ORB_SLAM3/build.sh
#build ORB_SLAM3
WORKDIR /ORB_SLAM3
RUN ps && ls
RUN chmod +x build.sh
RUN ./build.sh

WORKDIR /

