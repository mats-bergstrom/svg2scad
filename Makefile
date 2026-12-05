######################### -*- Mode: Makefile-Gmake -*- ########################
## Copyright (C) 2026, Mats
## 
## File name       : Makefile
## Description     : for svg2scad
## 
## Author          : Mats
## Created On      : Sun Jan 11 21:03:31 2026
## 
## Last Modified By: Mats
## Last Modified On: Thu Dec  3 16:57:51 2026
## Update Count    : 29
###############################################################################


LDLIBS = -ltinyxml2
LDFLAGS = -g

CXXFLAGS = -g

CC=g++

.PHONY : clean

all: svg2scad

svg2scad: svg2scad.o SVG.o SVGPath.o SVGTrans.o SVGText.o str.o

svg2scad.o: svg2scad.cpp SVG.hpp

SVG.o: SVG.cpp SVG.hpp

SVGPath.o: SVGPath.cpp SVG.hpp str.hpp

SVGTrans.o: SVGTrans.cpp SVG.hpp str.hpp

SVGText.o: SVGText.cpp SVG.hpp str.hpp

str.o: str.cpp str.hpp

#s2s.o: s2s.cpp s2s.hpp str.hpp

#s2d.o: s2d.cpp s2d.hpp s2s.hpp str.hpp

#s2t.o: s2t.cpp s2t.hpp s2s.hpp str.hpp

#str.o: str.cpp str.hpp

clean:
	rm *.o *~ svg2scad
