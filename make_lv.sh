#!/bin/bash
check()
{
    VALUE=$?
	if test $VALUE != 0
	then
		exit $VALUE
	fi
    return 0;
}

if test "$DEBUG" = "1"
then
OPTIONS="-g -ggdb -D DEBUG -D DEBUG1"
else
OPTIONS="-O2"
fi

gcc $OPTIONS -I../TameShrew_osgART/include -I../osgearth/build_include -I../osgearth/src -W -Wall -fPIC -c Datum.cpp Garmin.cpp LiveView.cpp NMEA.cpp PlaybackVideo.cpp SerialStream.cpp SocketStream.cpp USBFinder.cpp USBStream.cpp common.cpp
check
libtool --mode=link gcc $OPTIONS -L../TameShrew_ARToolKit5 -L../TameShrew_osgART/lib -L../osgearth/src/osgEarth Datum.o Garmin.o LiveView.o NMEA.o PlaybackVideo.o SerialStream.o SocketStream.o USBFinder.o USBStream.o common.o -lAR -lARvideo -lGL -lstdc++ -lexif -ljpeg -lm -losg -losgART -losgDB -losgEarth -losgGA -losgParticle -losgSim -losgText -losgUtil -losgViewer -lportaudio -ltiff -lusb-1.0 -lz -lOpenThreads -o LiveView
check
ls -l LiveView
check
