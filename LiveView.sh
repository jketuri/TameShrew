#!/usr/bin/bash

export LD_LIBRARY_PATH=../TameShrew_osgART/lib:../osgearth/src/osgEarth:../osgearth/src/osgEarthDrivers/earth
./LiveView ../osgearth/tests/annotation.earth
