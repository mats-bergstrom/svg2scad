//                              -*- Mode: C++ -*- 
// Copyright (C) 2026, Mats
// 
// File name       : trans.hpp
// Description     : Transformation handling.
// 
// Author          : Mats
// Created On      : Sun Apr  5 21:47:20 2026
// 
// Last Modified By: Mats
// Last Modified On: Sat Apr 18 09:59:40 2026
// Update Count    : 21
// 


#ifndef __TRANS_HPP__
#define __TRANS_HPP__ (1)

#include "s2s.hpp"


class TMat {
    // x' = a*x + c*y + e
    // y' = b*x + d*y + f
 public:
    double a, c, e;
    double b, d, f;

    TMat() :
	a(1), c(0), e(0),
	b(0), d(1), f(0)	{};
    TMat(double aa, double cc, double ee,
	 double bb, double dd, double ff ) :
	a(aa), c(cc), e(ee),
	b(bb), d(dd), f(ff)	{}

    const TMat& matrix(double aa, double cc, double ee,
		       double bb, double dd, double ff ) {
	a=aa;c=cc;e=ee;
	b=bb;d=dd;f=ff;
	return *this;
    };
    const TMat& translate(double dx, double dy=0) {
	a=1; c=0; e=dx;
	b=0; d=1; f=dy;
	return *this;
    };
    const TMat& scale(double sx, double sy=1) {
	a=sx; c=0;  e=0;
	b=0;  d=sy; f=0;
	return *this;
    };
    const TMat& rotate(double phi) {
	a=cos(phi); c=-sin(phi); e=0;
	b=sin(phi); d= cos(phi); f=0;
	return *this;
    };
    const TMat& scewX(double phi) {
	a=1; c=tan(phi); e=0;
	b=0; d=1;        f=0;
	return *this;
    };
    const TMat& scewY(double phi) {
	a=1;        c=0; e=0;
	b=tan(phi); d=1;        f=0;
	return *this;
    };

    TMat	operator*( const TMat& that);
    XYPoint	operator*( const XYPoint x) {
	XYPoint y(0,0);
	y.x = this->a * x.x + this->c * x.y + this->e;
	y.y = this->b * x.x + this->d * x.y + this->f;
	return y;
    };

    bool parse( const char* s );
    
    ostream& cvs(ostream& os) const;
};

inline ostream& operator<< ( ostream& os, const TMat& x ) { return x.cvs(os); }


class TransToken {
public:
    enum TKind {
	TK_None= 0,
	TK_Value,
	TK_Matrix,
	TK_Translate,
	TK_Scale,
	TK_Rotate,
	TK_ScewX,
	TK_ScewY,
	TK_LeftPar,
	TK_RightPar,
	TK_Separator
    };

    TKind kind;
    double val;

    TransToken() : kind(TK_None), val(0) {};

    int parse(const char* s);

    ostream& cvs(ostream& os) const;

};

inline ostream& operator<< ( ostream& os, const TransToken& x ) { return x.cvs(os); }


typedef deque<TransToken> TransTokenL_t;

class TransTokenList : public TransTokenL_t {
public:
    int parse(const char* s);

    int match(const_iterator i, TransToken::TKind k, unsigned n, double* vv);

    ostream& cvs(ostream& os) const;
};

inline ostream& operator<< ( ostream& os, const TransTokenList& x ) { return x.cvs(os); }



#endif
