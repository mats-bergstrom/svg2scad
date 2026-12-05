//                              -*- Mode: C++ -*- 
// Copyright (C) 2026, Mats
// 
// File name       : SVGPath.cpp
// Description     : Path handling
// 
// Author          : Mats
// Created On      : Thu Nov 19 19:07:05 2026
// 
// Last Modified By: Mats
// Last Modified On: Sat Dec  5 17:23:10 2026
// Update Count    : 90
// 

#include "SVG.hpp"

#include "str.hpp"

#include <sstream>



#if 1
#define MYASSERT( P ) do{myassert(P,#P,__PRETTY_FUNCTION__);}while(0)
#else
#define MYASSERT( P ) do{}while(0)
#endif
void myassert(int predicate, const char* pstr, const char* s)
{
    if ( !predicate ) {
	cout << endl << "ASSERT(" << pstr << ") failed at " << s << endl;
	abort();
    }
}

#define FIXME(X) do{if(opt_fixme)cout<<"FIXME "<<__PRETTY_FUNCTION__<<" : "<<X<<endl;}while(0)




// -----------------------------------------------------------------------------
// Classes to parse SVG path and hold SVG data

class SVGPathToken {
    // Path Data token :: ([MmLl...] | number)
public:
    char c;				// 0 or one of MmLlHhVvCcZzQq...
    double d;				// number iff c==0

    // - - - - - - - - - - - - - - - - - - - - - - - - 
    SVGPathToken() : c(0), d(0) {};
    SVGPathToken(char cc) : c(cc), d(0) {};
    SVGPathToken(double dd) : c(0), d(dd) {};

    ostream& cvs(ostream& os) const {
	if ( c ) {
	    os << c;
	}
	else {
	    os << d;
	}
	return os;
    };
    
};

ostream& operator<<(ostream& os, const SVGPathToken& x) {return x.cvs(os);}


typedef deque<SVGPathToken> SVGPathTokenList_t;
typedef SVGPathTokenList_t::const_iterator SVGPathTLIter_t;


// -----------------------------------------------------------------------------

class SVGPathTokenList : public SVGPathTokenList_t {
public:
    //    SVGPathTokenList_t tl;

    // - - - - - - - - - - - - - - - - - - - - - - - - 
    SVGPathTokenList() : SVGPathTokenList_t() {};

    // Parse the path "d" attribute into a list of tokens.
    void tokenise( const char* s );
    
    ostream& cvs(ostream& os) const {
	const_iterator i;
	os << "{ ";
	for(i=begin(); i != end();++i ) {
	    os << *i << ' ';
	}
	os << '}';
	return os;
    };

};

ostream& operator<<(ostream& os, const SVGPathTokenList& x) {return x.cvs(os);};



inline void
skip_ws_c( const char* &s )
{
    while ( in_set( *s, " \t\n\r," ) )
	++s;
}



void
SVGPathTokenList::tokenise( const char* s )
{
    int n = 0;
    char state = ' ';			// Next token must be a command.
    while( *s ) {
	skip_ws_c(s);
	if ( state == ' ' ) {
	    // We MUST have a command
	    if ( in_set( *s, "Zz" ) ) {		// Z -
		SVGPathToken t('Z');		// Z and z are identical...
		push_back(t);
		++n;
		state = ' ';
		++s;
	    }
	    else if ( in_set(*s,"MmLlHhVvCc") ) {	// <X> number+
		SVGPathToken t(*s);
		push_back(t);
		++n;
		state = *s;
		++s;
	    }
	    else {
		SVGPathToken t('?');
		push_back(t);
		++n;
		state = '?';
		++s;
		return;
	    }
	}
	else {
	    // Either a command or a number.
	    
	    if ( in_set(*s, "ZzMmLlHhVvCc") ) {
		// A command, set state and loop.
		state = ' ';
	    }
	    else {
		// Must be a number
		char* s_end = 0;
		double d = strtod( s, &s_end );
		if ( s_end == s ) {
		    // Not a number! ERROR!
		    SVGPathToken t('?');
		    push_back(t);
		    ++n;
		    state = '?';	// Mark that it's bad.
		    ++s;
		    return;
		}
		else {
		    SVGPathToken t(d);
		    push_back(t);
		    ++n;
		    s = s_end;
		}
	    }
	}
    }
}

// -----------------------------------------------------------------------------
// SVG Point

ostream&
operator <<(ostream& os, const SVGPoint& x)
{
    return x.cvs(os);
}



bool operator== (const SVGPoint& a, const SVGPoint& b) {
    return ((a.x == b.x) && (a.y==b.y));
}



int
SVGPoint::parse(SVGPathTLIter_t i, SVGPathTLIter_t end)
// Create a point from two numbers in a token list.
// Return no of tokens conusumed (0 or 2).
{

    if ( i == end ) return 0;
    if ( i->c ) return 0;
    x = i->d;
    ++i;

    if ( i == end ) return 0;
    if ( i->c ) return 0;
    y = i->d;

    return 2;
}



int
SVGPoint::parse(SVGPathTLIter_t i, SVGPathTLIter_t end,
		unsigned N, SVGPoint* p)
// Create N points from 2*N tokens in a token list.
// Returns no of tokens consumed, 0 or 2*N
{
    int n = 0;
    int j;
    for ( j = 0; j < N; ++j ) {
	int k = p->parse(i,end);
	if ( k != 2 ) return 0;
	++p;
	n += 2;
	i += 2;
    }
    return n;
}


ostream& operator<<( ostream& os, const SVGPointList_t& x) {
    SVGPointListIter_t i = x.begin();
    SVGPointListIter_t end = x.end();
    while ( i != end ) {
	os << ' ' << *i;
	++i;
    }
    return os;
}


// -----------------------------------------------------------------------------




// -----------------------------------------------------------------------------

class SVGSegment {
public:
    // Used for both SVG Path Segments and for building the final
    // list of SVGPoints in the SVGPath class, type=='P'
    
    char		type;		// Segment type.
    SVGPointList_t	pl;		// Point list.

    // Segment types.
    // XY Segments
#define s2D_ST_None	'?'	// Empty
#define s2D_ST_XYPath	'P'	// Path.  Abs. P+, For simple point list.

    // SVG Segment types.
#define s2D_ST_M	'M'	// MoveTo Abs: P+
#define s2D_ST_m	'm'	// MoveTo Rel 
#define s2D_ST_Z	'Z'	// Closepath: -
#define s2D_ST_L	'L'	// Lineto Abs: P+
#define s2D_ST_l	'l'	// Lineto Rel
#define s2D_ST_H	'H'	// Horizontal LineTo Abs
#define s2D_ST_h	'h'	// Horizontal LineTo Rel
#define s2D_ST_V	'V'	// Vertical LineTo Abs
#define s2D_ST_v	'v'	// Vertical LineTo Rel
#define s2D_ST_C	'C'	// CubicCurveTo Abs: (P1 P2 P)+
#define s2D_ST_c	'c'	// CubicCurveTo Rel
#define s2D_ST_S	'S'	// Shorthand CubicCurveTo Abs: (P2 P)+
#define s2D_ST_s	's'	// Shorthand CubicCurveTo Rel
#define s2D_ST_Q	'Q'	// QuadraticCurveTo Abs: (P1 P)+
#define s2D_ST_q	'q'	// QuadraticCurveTo Rel
#define s2D_ST_T	'T'	// Shorthand QuadraticCurveTo Abs: P+
#define s2D_ST_t	't'	// Shorthand QuadraticCurveTo Rel
#define s2D_ST_A	'A'	// Elliptical Arc Abs: (R a f f f P)+
#define s2D_ST_a	'a'	// Elliptical Arc rel: (R a f f f P)+

    SVGSegment(char t=s2D_ST_None) : type(t), pl() {};

    int parse(SVGPathTLIter_t i,
	      SVGPathTLIter_t end);

    // Append other segments to this and convert to SVGSegmentsinple 'P' Path.
    int append(const SVGSegment& seg);

    // Append a point. Avoid Duplicates.
    void append(const SVGPoint& p);
	
    void remove_duplicates();

    ostream& cvs( ostream& os ) const {
	return os << type << pl;
    }


    ostream& unparse_scad(ostream& os) const {
	return os << pl;
    }

};


typedef deque<SVGSegment>			SVGSegmentList_t;
typedef SVGSegmentList_t::const_iterator	SVGSegmentListIter_t;
typedef SVGSegmentList_t::iterator		SVGSegmentListVarIter_t;


ostream& operator<<( ostream& os, const SVGSegment& x);
ostream& operator<<( ostream& os, const SVGSegmentList_t& x);

int
SVGSegment::parse(SVGPathTLIter_t i, SVGPathTLIter_t end)
{
    // We cannot start with a number.
    if ( i->c == 0 ) {
	type = s2D_ST_None;
	DD(type);
	return 1;
    }

    else if ( in_set( i->c, "Zz" ) ) {
	// Not followed by a number.
	type = s2D_ST_Z;
	return 1;
    }
    
    else if ( in_set( i->c, "MmLlTtCcSsQq" ) ) { // <X> (3xPoint)+
	int n = 0;
	int m = 0;
	int k;
	int k_max = 3;
	SVGPoint p[3];

	switch ( i->c ) {
	case 'C':
	case 'c':
 	    k_max = 3;
	    break;
	case 'S':
	case 's':
	case 'Q':
	case 'q':
	    k_max = 2;
	    break;
	case 'M':
	case 'm':
	case 'L':
	case 'l':
	case 'T':
	case 't':
	    k_max = 1;
	    break;
	default:
	    abort();
	};
	
	type = i->c;
	++i;
	++n;

	MYASSERT( k <= 3 );

	k = SVGPoint::parse(i,end, k_max, p);
	if ( k != 2*k_max ) return -1;
	n += k;
	i += k;
	for ( k = 0; k < k_max; ++k )
	    pl.push_back( p[k] );

	while ( i != end ) {
	    if ( i->c != 0 ) break;
	    k = SVGPoint::parse(i,end, k_max, p);
	    if ( k != 2*k_max ) return -1;
	    n += k;
	    i += k;
	    for ( k = 0; k < k_max; ++k )
		pl.push_back( p[k] );
	}
	return n;
    }

    else if (in_set( i->c, "HhVv" )) {
	int n = 0;
	SVGPoint p;

	// Fixme replace to L or l
	type = i->c;
	++i;
	++n;

	if ( i->c != 0 )
	    return -1;

	if ( type == 'H' || type == 'h' ) {
	    p.x = i->d;
	    p.y = 0;
	}
	else {
	    p.x = 0;
	    p.y = i->d;
	}
	++i;
	++n;

	pl.push_back( p );
	
	return n;
    }
    else {
	abort();
    }

    return 0;
}



int
SVGSegment::append( const SVGSegment& seg)
// Append a segment to this segment transformed to simple point data.
{
    if ( type != s2D_ST_XYPath ) {
	// *this must be an SVGPath
	cout << "Warning append to non XYPath.  IGNORED!" << endl;
	return -1;
    }

    // Current point for the segment to add.
    // Use last point unless empty.
    SVGPoint cP(0,0);
    if ( !pl.empty() )
	cP = pl.back();

    // If the segment to add is empty it must be a "closepath".
    if ( seg.pl.empty() && (seg.type != s2D_ST_Z) )
	return 0;

    
    SVGPointListIter_t i = seg.pl.begin();
    SVGPointListIter_t end = seg.pl.end();

    // M/m starts a new path segment.
    if ( (seg.type == s2D_ST_M) ||
	 (seg.type == s2D_ST_m) ) {
	if ( pl.empty() ) {
	    // If there is no other path segment just add initial point.
	    // Both M and m uses absolute coordinates in this case.
	    cP = *i;
	    append( cP ); // pl.push_back( cP );
	    ++i;
	    // Then catch the rest of the points (if any) below.
	}
	else {
	    // Start of an additional path segment.
	    // This is not implemented correctly!
	    cout << "Warning: additional path segment." << endl;
	    if ( seg.type == s2D_ST_M) {
		cP = *i;
	    }
	    else {
		cP += *i;
	    }
	    // This is not handled corretly...
	    append( cP ); //pl.push_back( cP );
	    ++i;
	}
    }

    // Points for Splines
    SVGPoint P0, P1, P2, P3;
    
    switch ( seg.type ) {
    case s2D_ST_None:			// Ignore
	break;

    case s2D_ST_XYPath:			// Just append as is.
	while ( i != end ) {
	    append( *i ); //pl.push_back( *i );
	    ++i;
	}
	break;

    case s2D_ST_L:			// Lineto ABS
    case s2D_ST_M:			// Moveto ABS, As Lineto!
	while ( i != end ) {
	    append( *i ); //pl.push_back( *i );
	    ++i;
	}
	break;

    case s2D_ST_l:			// Lineto, rel
    case s2D_ST_m:			// Moveto Rel, as l!
	while ( i != end ) {
	    SVGPoint p = *i;
	    p += cP;
	    append( p ); //pl.push_back( p );
	    ++i;
	    cP = p;
	}
	break;
	
    case s2D_ST_Z:			// Closepath
	if ( i != end ) {
	    cout << "Warning.  Z/z with points should not happend!" << endl;
	}
	if ( !pl.empty() ) {
	    append( pl.front() ); //pl.push_back( pl.front() );
	}
	else {
	    cout << "Warning: Closepath of empty path!" << endl;
	}
	break;

    case s2D_ST_H:
	while ( i != end ) {
	    SVGPoint p = cP;
	    p.x = i->x;
	    append( p ); //pl.push_back( p );
	    ++i;
	}
	break;
	
    case s2D_ST_h:
	while ( i != end ) {
	    SVGPoint p = cP;
	    p.x += i->x;
	    append( p ); //pl.push_back( p );
	    ++i;
	    cP = p;
	}
	break;

    case s2D_ST_V:
	while ( i != end ) {
	    SVGPoint p = cP;
	    p.y = i->y;
	    append( p ); //pl.push_back( p );
	    ++i;
	}
	break;

    case s2D_ST_v:
	while ( i != end ) {
	    SVGPoint p = cP;
	    p.y += i->y;
	    append( p ); //pl.push_back( p );
	    ++i;
	    cP = p;
	}
	break;

    case s2D_ST_C:			// Cubic Spline, Abs.
	while ( i != end ) {
	    P0 = cP;
	    P1 = *i;
	    ++i; if ( i == end ) break;
	    P2 = *i;
	    ++i; if ( i == end ) break;
	    P3 = *i;
	    ++i;

	    double t;
	    double dL = opt_dL;
	    SVGPoint dP = P3;
	    dP -= P0;
	    double L = dP.abs();
	    unsigned N = ceil( L/dL ) + 1;
	    double dt = 1.0/N;

	    for ( t = dt; t <= 1; t += dt ) {
		double s = (1-t);
		double t2 = t*t;
		double s2 = s*s;
		SVGPoint p;
		p.x = P0.x * s*s2 + 3*P1.x * t*s2 + 3*P2.x * t2*s + P3.x * t2*t;
		p.y = P0.y * s*s2 + 3*P1.y * t*s2 + 3*P2.y * t2*s + P3.y * t2*t;
		append( p ); //pl.push_back( p );
	    }
	    append( P3 ); //pl.push_back( P3 );
	    
	    cP = P3;
	}
	break;
	
    case s2D_ST_c:			// Cubic Spline, Rel.
	while ( i != end ) {
	    P0 = cP;
	    
	    P1 = *i;
	    ++i; if ( i == end ) break;
	    P2 = *i;
	    ++i; if ( i == end ) break;
	    P3 = *i;
	    ++i;

	    P1 += cP;
	    P2 += cP;
	    P3 += cP;

	    double t;
	    double dL = opt_dL;
	    SVGPoint dP = P3;
	    dP -= P0;
	    double L = dP.abs();
	    unsigned N = ceil( L/dL ) + 1;
	    double dt = 1.0/N;

	    for ( t = dt; t < 1; t += dt ) {
		double s = (1-t);
		double t2 = t*t;
		double s2 = s*s;
		SVGPoint p;
		p.x = P0.x * s*s2 + 3*P1.x * t*s2 + 3*P2.x * t2*s + P3.x * t2*t;
		p.y = P0.y * s*s2 + 3*P1.y * t*s2 + 3*P2.y * t2*s + P3.y * t2*t;

		append( p ); //pl.push_back( p );
	    }
	    append( P3 ); //pl.push_back( P3 );
	    cP = P3;
	}
	break;

    default:
	cout << "Path tag not implemented: " << seg.type << endl;
	break;
    }

    return 1;
}



void
SVGSegment::append(const SVGPoint& p)
{
    // FIXME: Change to always add, (unless equal), then remove duplicates
    //		after all transformations are done.
    if ( !pl.empty() ) {
	SVGPoint b = pl.back();
	b -= p;
	double r = b.abs();
	if ( r < opt_dR ) {
	    if ( 0 && opt_d ) {
		cout << "pl.back() == p : " << pl.back() << "==" << p << endl;
	    }
	    return;
	}
	else if ( 0 && opt_d ) {
	    cout << "pl.back() != p : " << pl.back() << "!=" << p << endl;
	}
    }
    pl.push_back( p );
}



void
SVGSegment::remove_duplicates()
{
    // FIXME: use opt_dR, use a temporary list to add to?
    if ( type == s2D_ST_XYPath ) {
	SVGPointListIter_t i =   pl.begin();
	SVGPointListIter_t i_end = pl.end();
	SVGPointListIter_t p = i;
	if ( i != i_end ) {
	    ++i;
	}
	while ( i != i_end ) {
	    if ( *i == *p )
		pl.erase(p);
	    p = i;
	    ++i;
	};
	    
    }
    else {
	// Ignore for now.
    }
}



ostream& operator<<( ostream& os, const SVGSegment& x) {
    return x.cvs(os);
}

    

ostream& operator<<( ostream& os, const SVGSegmentList_t& x) {
    SVGSegmentListIter_t i = x.begin();
    SVGSegmentListIter_t end = x.end();
    os << '[';
    while (i != end) {
	os << '[';
	os << *i;
	os << ']';
	++i;
	if ( i != end )
	    os << ", ";
    }
    os << ']';
    return os;
}

// -----------------------------------------------------------------------------
// SVGSection

// TODO: Add sections to SVGPaths.
//	 For now, just use a single segment list.

// -----------------------------------------------------------------------------

static bool
add_debug(XMLElement* e, const char* attr, const char* str)
{

    // Create an element named "debug", with attr="attr"
    XMLElement* d = e->InsertNewChildElement("debug");
    if ( !d )
	return false;

    d->SetAttribute( "attribute", attr );
    d->SetText(str);

    return true;
}


int
SVGPath::parse_d()
{
    // TODO: Allow for Sections

    const char* d_str = e->Attribute("d");
    if ( !d_str ) {
	cout << "Warning: Path " << name << " without path data."
	     << endl;
	return -1;
    }

    // Tokenise the d-attribute string
    SVGPathTokenList tl;
    tl.tokenise( d_str );

    if ( opt_t && opt_d ) {
	ostringstream oss;
	oss <<  endl << tl << endl;
	add_debug( e, "token_list", oss.str().c_str() );
    }


    // Translate tokens to segments
    SVGSegmentList_t sl;
    SVGPathTokenList::const_iterator i     = tl.begin();
    SVGPathTokenList::const_iterator i_max = tl.end();
    while ( i != i_max ) {
	SVGSegment seg;
	int n;
	n = seg.parse(i,i_max);
	if ( n < 0 )
	    break;
	i += n;
	sl.push_back ( seg );
    }
    
    if ( opt_t && opt_d ) {
	ostringstream oss;
	oss << endl << sl << endl;
	add_debug( e,"SegmentList", oss.str().c_str() );
    }

    
    // Translate the segments to a list of points.
    point_list.clear();
    SVGSegment simple_seg;
    simple_seg.type = s2D_ST_XYPath;    
    
    SVGSegmentList_t::const_iterator is     = sl.begin();
    SVGSegmentList_t::const_iterator is_max = sl.end();
    while ( is != is_max ) {
	int n = simple_seg.append( *is );
	if ( n < 0 )
	    break;
	++is;
    }
    if ( opt_t && opt_d ) {
	ostringstream oss;
	oss << endl << simple_seg << endl;
	add_debug( e,"points", oss.str().c_str() );
    }

    // Set the final point list.
    point_list.swap( simple_seg.pl );

    // Find bounding box.
    calc_bb();

    
    
    return 0;
}





void
SVGPath::calc_bb()
{
    SVGPointList_t::const_iterator ip     = point_list.begin();
    SVGPointList_t::const_iterator ip_max = point_list.end();
    if ( ip != ip_max ) {
	bb_min = point_list.front();
	bb_max = bb_min;
	++ip;
    }
    while ( ip != ip_max ) {
	SVGPoint p = *ip;
	if ( p.x < bb_min.x ) bb_min.x = p.x;
	if ( p.y < bb_min.y ) bb_min.y = p.y;
	if ( p.x > bb_max.x ) bb_max.x = p.x;
	if ( p.y > bb_max.y ) bb_max.y = p.y;
	++ip;
    }
    if ( opt_t ) {
	ostringstream oss;
	oss << bb_min << ',' << bb_max;
	set_attribute("bbox", oss.str().c_str() );
    }

}



ostream&
SVGPath::
unparse(ostream& os) const
{
    os << endl
       << "// Path \"" << name << "\" (" << point_list.size() << ')' << endl
       << name << "_min = " << bb_min << ';' << endl
       << name << "_max = " << bb_max << ';' << endl
       << name << "_N   = " << point_list.size() << ';' << endl
       << name << "_path = [" << endl;

    SVGPointList_t::const_iterator i = point_list.begin();
    SVGPointList_t::const_iterator i_end = point_list.end();
    if ( i != i_end )
	os << "\t" << *i;
    ++i;
    while ( i != i_end ) {
	os << ',' << endl
	   << "\t" << *i;
	++i;
    }
    os << endl
       << "];" << endl
       << endl;
    return os;
}

