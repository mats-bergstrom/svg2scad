//                              -*- Mode: C++ -*- 
// Copyright (C) 2026, Mats
// 
// File name       : trans.cpp
// Description     : Transformations
// 
// Author          : Mats
// Created On      : Sun Apr  5 22:32:58 2026
// 
// Last Modified By: Mats
// Last Modified On: Mon Nov 16 18:42:02 2026
// Update Count    : 35
// 

#include "trans.hpp"
#include "str.hpp"



TMat
TMat::operator*( const TMat& that)
{
    double a1 = a;	double c1 = c;		double e1 = e;
    double b1 = b;	double d1 = d;		double f1 = f;

    double a2 = that.a;	double c2 = that.c;	double e2 = that.e;
    double b2 = that.b;	double d2 = that.d;	double f2 = that.f;

    double a3 = a2*a1+c2*b1; double c3 = a2*c1+c2*d1; double e3 = a2*e1+c2*f1+e2;
    double b3 = b2*a1+d2*b1; double d3 = b2*c1+d2*d1; double f3 = b2*e1+d2*f1+f2;

    return TMat(a3,c3,e3,b3,d3,f3);
}



ostream&
TMat::cvs(ostream& os) const
{
    os << "[[" << a << ','<< c << ',' << e
       << "][" << b << ','<< d << ',' << f << "]]";
    return os;
}



ostream&
TransToken::cvs( ostream& os ) const
{
    os << '{';
    switch (kind) {
    case TK_None:	os << "NONE";		break;
    case TK_Value:	os << "Value=" << val;	break;
    case TK_Matrix:	os << "Matrix";		break;
    case TK_Translate:	os << "Translate";	break;
    case TK_Scale:	os << "Scale";		break;
    case TK_Rotate:	os << "Rotate";		break;
    case TK_ScewX:	os << "ScewX";		break;
    case TK_ScewY:	os << "ScewY";		break;
    case TK_LeftPar:	os << "LeftPar";	break;
    case TK_RightPar:	os << "RightPar";	break;
    case TK_Separator:	os << "Separator";	break;
    default:		os << "*BAD*";		break;
    }
    os << '}';
    return os;
}



int
TransToken::parse(const char* s)
{
    int n = 0;

    kind = TK_None;
    val= 0;

    if ( !s || !*s )
	return 0;
    
    skip_ws(s);

    if ( !s || !*s )
	return 0;

    if ( !strncmp(s,"matrix",6) ) {
	kind = TK_Matrix;
	n = 6;
    }
    else
    if ( !strncmp(s,"translate",9) ) {
	kind = TK_Translate;
	n = 9;
    }
    else
    if ( !strncmp(s,"scale",5) ) {
	kind = TK_Scale;
	n = 5;
    }
    else
    if ( !strncmp(s,"rotate",6) ) {
	kind = TK_Rotate;
	n = 6;
    }
    else
    if ( !strncmp(s,"scewX",5) ) {
	kind = TK_ScewX;
	n = 5;
    }
    else
    if ( !strncmp(s,"scewY",5) ) {
	kind = TK_ScewY;
	n = 5;
    }
    else
    if ( *s == '(' ) {
	kind = TK_LeftPar;
	n = 1;
    }
    else
    if ( *s == ')' ) {
	kind = TK_RightPar;
	n = 1;
    }
    else
    if ( *s == ';' ) {
	kind = TK_Separator;
	n = 1;
    }
    else
    if ( *s == ',' ) {
	kind = TK_Separator;
	n = 1;
    }

    else {
	char* e;
	val = strtod( s, &e );
	if ( e != s ) {
	    n = e - s;
	    kind = TK_Value;
	}
	else {
	    val= 0;
	}
    }
    return n;
}




ostream&
TransTokenList::cvs(ostream& os) const
{
    TransTokenList::const_iterator i = begin();
    TransTokenList::const_iterator i_max = end();
    os << '[';
    while ( i != i_max ) {
	os << *i;
	++i;
	if ( i != i_max )
	    os << ',';
    }
    os << ']';
    return os;
}



int
TransTokenList::parse(const char* s)
{
    int n = 0;
    clear();
    if ( !s )
	return 0;
    
    while ( *s ) {
	TransToken tt;
	DD(s);
	int i = tt.parse( s );
	DD(i);
	DD(tt);
	if ( !i )
	    break;
	push_back( tt );
	n += i;
	s += i;
    }
    return n;
}



int
TransTokenList::match( const_iterator i,
		       TransToken::TKind k, unsigned n, double* vv)
// <kind> '(' <val> [',' <val>] ')'
{
#if 0
    nv = 0;
    rv = 0;
    do {
	if ( i == end() )		break;
	if ( i->kind != k )		break;

	if ( !n )
	    return 1;

	rv = -1;			// Error.

	++i;
	if ( i == end() )		break;
	if ( i->kind != TK_LeftPar )	break;


	++i;
	if ( i == end() )		break;
	if ( i->kind != TK_Value )	break;
	*vv = val;
	++vv;
	
    ++i;
    if ( 1 == end() )
	return -1;
    if ( i->kind != TK_Value )
	return -1;

    } while (0);
    return rv;
#endif
    return -1;
}


#if 0
int
TMat::parse(TransTokenList::const_iterator& i,
	    TransTokenList::const_iterator& i_max )
{
#if 0
    int n = 0;
    TKind t_translate[] = [TK_Translate,TK_LeftPar,TK_Value,TK_Separator,TK_Value,TK_RightPar];

    while ( i < i_max ) {
	if ( i->kind == TK_None ) {
	    ++i;
	}
	else
	if ( i->kind == TK_Separator ) {
	    ++i;
	}
	else
	    if ( match(t_translate,2))
    }
#endif
    return -1;
}
#endif


bool
TMat::parse( const char* s )
{
    *this = TMat();			// Set to unit.
    if ( !s )
	return false;
    if ( !*s )
	return true;

    DD( s );
    TransTokenList ttl;
    int n = ttl.parse( s );
    DD( n );
    DD( ttl );
    
    if ( *(s+n) != 0 )
	return false;


    // Now Interpret the token list.
    TransTokenList::const_iterator i = ttl.begin();
    TransTokenList::const_iterator i_max = ttl.end();
    while ( i != i_max ) {
	TMat M;
	int n = -1; //M.parse(i,i_max);
	if ( i->kind == TransToken::TK_None ) {
	}
	//TBD else if (i->kind == 
	    
	if ( n < 0 )
	    break;
	i += n;

	DD( *this );
	DD( M );
	*this = *this * M;
	DD( M );
    }
    
    return true;
}
