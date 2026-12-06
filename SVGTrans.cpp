//                              -*- Mode: C++ -*- 
// Copyright (C) 2026, Mats
// 
// File name       : SVGTrans.cpp
// Description     : Transformations.
// 
// Author          : Mats
// Created On      : Sat Dec  5 12:56:46 2026
// 
// Last Modified By: Mats
// Last Modified On: Sun Dec  6 15:08:05 2026
// Update Count    : 48
// 


#include "SVG.hpp"

#include <sstream>


// -----------------------------------------------------------------------------
// Parsing of transform attribute
//	matrix()
//	translate()
//	scale()
//	rotate()
//	scewx()
//	scewy()


class TransToken {
    // Token of attribute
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
    double val;				// only used if kind==TK_Value

    TransToken() : kind(TK_None), val(0) {};

    int set(const char* s);		// Parse s, return chars consumed.

    ostream& cvs(ostream& os) const;

};

inline ostream& operator<< ( ostream& os, const TransToken& x )
	{ return x.cvs(os); }


typedef deque<TransToken> TransTokenL_t;

class TransTokenList : public TransTokenL_t {
public:
    int set(const char* s);
    int interpret(SVGTrans& t);

    int match(const_iterator i, double* A,
	      TransToken::TKind k, unsigned n_man, unsigned n_opt );
    int	match(const_iterator i, SVGTrans& T);

    ostream& cvs(ostream& os) const;
};

inline ostream& operator<< ( ostream& os, const TransTokenList& x )
	{ return x.cvs(os); }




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
TransToken::set(const char* s)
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
TransTokenList::set(const char* s)
{
    int n = 0;
    clear();
    if ( !s )
	return 0;

    // Tokenise
    while ( *s ) {
	TransToken tt;
	//	DT(s);
	int i = tt.set( s );
	//	DT(i);
	//	DT(tt);
	if ( !i )
	    break;
	// Shortcut -- ignore parenthesis and separators
	if ( (tt.kind != TransToken::TK_Separator) &&
	     (tt.kind != TransToken::TK_LeftPar) &&
	     (tt.kind != TransToken::TK_RightPar) ) {
	    push_back( tt );
	}
	n += i;
	s += i;
    }
    return n;
}



int
TransTokenList::match( const_iterator i, double* A,
		       TransToken::TKind k, unsigned n_man, unsigned n_opt )
// <kind> <val>*n_man <val>*n_opt, 
{
    int m_con = 0;
    int m_opt = 0;

    // Empty list, return 0.
    if ( i == end() )
	return 0;


    // Wrong kind, return 0.
    if ( i->kind != k )
	return 0;

    ++i;
    ++m_con;

    // Consume mandatory values.
    while ( n_man ) {
	if ( i == end() )			// Mandatory value missing.
	    return -1;
	if ( i->kind != TransToken::TK_Value )
	    return -1;			// Mandatory value missing.

	*A = i->val;

	++A;
	++i;
	++m_con;
	--n_man;
    }

    // Consume optional values.
    while ( n_opt ) {
	if ( i == end() ) {		// Optional value missing.
	    if ( !m_opt )		// Ignore if no optional consumed.
		break;
	    return -1;
	}
	if ( i->kind != TransToken::TK_Value ) {
	    if ( !m_opt )		// Ignore if no ptional consumed.
 		break;
	    return -1;			// Mandatory value missing.
	}

	*A = i->val;
	++i;
	++m_con;
	++m_opt;
	--n_opt;
	
    }

    return m_con;
}


int
TransTokenList::match(const_iterator i, SVGTrans& T)
{
    T.set_unit();

    double A[6] = {0,0,0,0,0,0};
    int m = 0;

    do {
	m = match( i, A, TransToken::TK_Matrix, 6, 0);
	if ( m < 0 ) break;
	if ( m ) {
	    T.set_mat( A[0], A[1], A[2], A[3], A[4], A[5] );
	    break;
	}

	A[1] = 0;			// Default y translation is 0
	m = match( i, A, TransToken::TK_Translate, 1, 1 );
	if ( m < 0 ) break;
	if ( m ) {
	    T.set_translate( A[0], A[1] );
	    break;
	}

	A[1] = 1;			// Default y scale is 1.
	m = match( i, A, TransToken::TK_Scale, 1, 1 );
	if ( m < 0 ) break;
	if ( m ) {
	    T.set_scale( A[0], A[1] );
	    break;
	}

	A[1] = 0; A[2] = 0;		// Default rotation origin is (0,0)
	m = match( i, A, TransToken::TK_Rotate, 1, 2 );
	if ( m < 0 ) break;
	if ( m ) {
	    T.set_rotate( A[0], A[1], A[2] );
	    break;
	}

	m = match( i, A, TransToken::TK_ScewX, 1, 0 );
	if ( m < 0 ) break;
	if ( m ) {
	    T.set_scew_x( A[0] );
	    break;
	}

	m = match( i, A, TransToken::TK_ScewY, 1, 0 );
	if ( m < 0 ) break;
	if ( m ) {
	    T.set_scew_y( A[0] );
	    break;
	}

    } while (0);

    return m;
}



SVGTrans&
SVGTrans::prepend( const SVGTrans& X)
{
    // this = X*this
    //A*B =	(Aa+Cb) (Ac+Cd) (Ae+Cf+E)
    //		(Ba+Db) (Bc+Dd) (Be+Df+F)

    // A*B =	(X.a*a+X.c*b) (X.a*c+X.c*d) (X.a*e+X.c*f+X.e)
    //		(X.b*a+X.d*b) (X.b*c+X.d*d) (X.b*e+X.d*f+X.f)

    double A = (X.a*a+X.c*b);
    double B = (X.b*a+X.d*b);
    double C = (X.a*c+X.c*d);
    double D = (X.b*c+X.d*d);
    double E = (X.a*e+X.c*f+X.e);
    double F = (X.b*e+X.d*f+X.f);

    a = A; b = B; c = C; d = D; e = E; f = F;

    return *this;
}

SVGPoint
SVGTrans::apply(const SVGPoint& p) const
{
    return SVGPoint( a*p.x + c*p.y + e, b*p.x + d*p.y + f );
}

ostream&
SVGTrans::cvs( ostream& os) const
{
    os << "{{" << a << ',' << c << ',' << e
       << "}{" << b << ',' << d << ',' << f << "}}";
    return os;
}


static void
add_t_attr(XMLElement* e, const SVGTrans& t)
{
    if ( opt_t && opt_dt ) {
	ostringstream oss;
	oss <<  t;
	e->SetAttribute( "trans", oss.str().c_str() );
    }
}



bool
SVGTrans::set(const char* t_str)
{
    if ( !t_str )
	return false;
    
    DT( t_str );

    // Tokenise.
    TransTokenList ttl;
    ttl.set( t_str );
    DT( ttl );

    // Set from the token list
    set_unit();
    TransTokenList::const_iterator i = ttl.begin();
    TransTokenList::const_iterator i_max = ttl.end();
    while ( i != i_max ) {
	SVGTrans T;
	int n;
	n = ttl.match(i,T);
	if ( !n ) {
	    // TransTokenList is not empty but cannot match.  ERROR!
	    cout << "Unrecognised token in transform attribute at " << *i 
		 << " ("<< t_str <<")" << endl;
	    return false;
	}
	else if ( n < 0 ) {
	    // Ill formed.
	    cout << "Error in transform attribute at " << *i 
		 << " ("<< t_str <<")" << endl;
	    return false;
	}
	DT(*this);
	DT(T);
	prepend(T);
	DT(*this);
	i += n;
    }
    
    return true;
}




int
SVGPath::parse_transform()
// Apply all transformation to the path.
{
    DT( name );

    const char* t_str = e->Attribute("transform");
    if ( !t_str )
	return 0;

    trans.set( t_str );

    add_t_attr( e, trans );
    return 0;
}


int
SVGGroup::parse_transform()
// Apply all transformation to the path.
{
    DT( this );

    const char* t_str = e->Attribute("transform");
    if ( !t_str )
	return 0;

    trans.set( t_str );

    add_t_attr( e, trans );
    return 0;
}



SVGTrans&
SVGTrans::set_rotate(double phi, double x, double y)
{
    a = cos(phi);	c = sin(phi);	e = (1-cos(phi))*x;
    b = -sin(phi);	d = cos(phi);	f = (1-cos(phi))*y;
    return *this;
}


SVGTrans&
SVGTrans::set_scew_x(double phi)
{
    a = 1;		c = tan(phi);	e = 0;
    b = 0;		d = 1;		f = 0;
    return *this;
}

SVGTrans&
SVGTrans::set_scew_y(double phi)
{
    a = 1;		c = 0;		e = 0;
    b = tan(phi);	d = 1;		f = 0;
    return *this;
}



int
SVGPath::transform( const SVGTrans& svg_trans )
{
    // Apply gtrans to each poin in the point list.

    SVGTrans T = gtrans;
    T.prepend( svg_trans );
    DT(T);
    SVGPointList_t::iterator i = point_list.begin();
    SVGPointList_t::iterator i_max = point_list.end();
    while ( i != i_max ) {
	SVGPoint& p_old = *i;
	SVGPoint  p_new = T.apply( p_old );
	DT( p_old );
	DT( p_new );
	p_old = p_new;
	++i;
    }
    calc_bb();
    return 0;
}
