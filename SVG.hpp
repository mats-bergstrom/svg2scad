//                              -*- Mode: C++ -*- 
// Copyright (C) 2026, Mats
// 
// File name       : SVG.hpp
// Description     : SVG tree of XML data.
// 
// Author          : Mats
// Created On      : Tue Nov 17 16:06:24 2026
// 
// Last Modified By: Mats
// Last Modified On: Sun Nov 22 15:08:56 2026
// Update Count    : 71
// 


#ifndef __SVG_hpp__
#define __SVG_hpp__ (1)

#include <cmath>

#include <string>
#include <deque>
#include <iostream>

#include <tinyxml2.h>

#include "str.hpp"

using namespace std;
using namespace tinyxml2;


// -----------------------------------------------------------------------------
// Globals
extern int opt_t;				// Save svg trees.
extern int opt_d;				// Debug prints.
extern int opt_dd;				// Debug prints.
extern int opt_v;				// Verbose mode.
extern int opt_fixme;				// Print FIXMEs.

extern double opt_dL;		       // 
extern double opt_dR;		       // Points are equal if |x-y|<dR


class SVGPoint;
class SVGTrans;
class SVGSvg;
class SVGGroup;
class SVGPath;
class SVGText;
class SVGPathToken;

typedef deque<SVGPathToken> SVGPathTokenList_t;
typedef SVGPathTokenList_t::const_iterator SVGPathTLIter_t;


// -----------------------------------------------------------------------------

#define LLE(x) cout << #x << " = " << x << endl

#define LL() do{cout<<__PRETTY_FUNCTION__<<endl;}while(0)
#define DLL() do{if(opt_dd)cout<<__PRETTY_FUNCTION__<<endl;}while(0)

#define PP(X) do{for(unsigned i=(X);i;--i)cout << "  ";}while(0)
#define DD(X) do{if(opt_dd)cout<<__PRETTY_FUNCTION__<<':'<<__LINE__<<" "<<#X<<"="<<X<<endl;}while(0)
#define PPD(L,X) do{if(opt_dd){PP(L);DD(X);}}while(0)
#define PLE(L,X) do{if(opt_dd){PP(L);LLE(X);}}while(0)


// -----------------------------------------------------------------------------


class SVGPoint {
    // Used for both SVG Path segment points and XY Segments
public:
    double x;
    double y;
    SVGPoint(double ax=0, double ay=0) : x(ax), y(ay) {};

    int parse(SVGPathTLIter_t i,
	      SVGPathTLIter_t end);

    static int parse(SVGPathTLIter_t i,
		     SVGPathTLIter_t end,
		     unsigned N, SVGPoint* p);


    SVGPoint& operator += (const SVGPoint& q) {
	x += q.x;
	y += q.y;
	return *this;
    };
    SVGPoint& operator -= (const SVGPoint& q) {
	x -= q.x;
	y -= q.y;
	return *this;
    };
    double abs() const {
	double z = x*x + y*y;
	z = sqrt( z );
	return z;
    };

    ostream& cvs( ostream& os ) const {
	return os << '[' << x << ',' << y << ']';
    };
    
};

typedef deque<SVGPoint>			SVGPointList_t;
typedef SVGPointList_t::const_iterator	SVGPointListIter_t;
typedef SVGPointList_t::iterator	SVGPointListVarIter_t;


ostream& operator<<( ostream& os, const SVGPoint& x);
ostream& operator<<( ostream& os, const SVGPointList_t& x);

bool operator== (const SVGPoint& a, const SVGPoint& b);


// -----------------------------------------------------------------------------

// Element Transformation
class SVGTrans {
public:
    int todo;
};


// Base class for all SVG nodes.
class SVGNode {
public:
    SVGNode( XMLElement* ee=0 ) : e(ee), is_visible(true) {}
    virtual SVGSvg* to_svg()     { return 0; }
    virtual SVGGroup* to_group() { return 0; }
    virtual SVGPath* to_path()   { return 0; }
    virtual SVGText* to_text()   { return 0; }
    virtual ostream& cvs(ostream& os) const
	{os<<"SVGNode{visible="<<is_visible<<"}"; return os;}

    void set_attribute(const char* attr, const char* val);
    
    XMLElement* e;
    bool is_visible;
};
inline ostream& operator<<(ostream& os, const SVGNode& n)
	{ return n.cvs(os); }


// -----------------------------------------------------------------------------
// Metastructure

// SVG Top class
class SVGSvg : public SVGNode {
public:
    SVGSvg( XMLElement* ee=0 ) : SVGNode(ee) {};
    virtual SVGSvg* to_svg()     { return this; }
};


// SVG Group
class SVGGroup : public SVGNode {
public:
    SVGGroup( XMLElement* ee=0 ) : SVGNode(ee), is_layer(false), trans() {};
    virtual SVGGroup* to_group() { return this; }
    bool is_layer;
    SVGTrans trans;
};


// SVG Path
class SVGPath : public SVGNode {
public:
    SVGPath( XMLElement* ee=0 )
	: SVGNode(ee), name(), trans(), point_list(),bb_min(),bb_max() {};
    virtual SVGPath* to_path()   { return this; }
    virtual ostream& cvs(ostream& os) const;

    int parse();			// Parse the "d" attribute.
    void calc_bb();			// Calculate bounding box.

    ostream& unparse(ostream& os) const;
    
    string		name;
    SVGTrans		trans;
    SVGPointList_t	point_list;
    SVGPoint		bb_min;
    SVGPoint		bb_max;
};


// SVG Text, 
class SVGText : public SVGNode {
public:
    SVGText( XMLElement* ee=0 ) : SVGNode(ee), str_list() {};
    virtual SVGText* to_text()   { return this; }
    StrList str_list;
};


// A list of paths.
typedef deque<SVGPath*> SVGPath_list_t;
void erase( SVGPath_list_t& pl);	// Delete contents
ostream& cvs(const SVGPath_list_t& pl, ostream& os);
inline ostream& operator<<(ostream& os, const SVGPath_list_t& pl)
	{ return cvs(pl,os); }

typedef deque<SVGText*> SVGText_list_t;
void erase( SVGText_list_t& tl);	// Delete contents


// -----------------------------------------------------------------------------

class SVGVisitor : public XMLVisitor {
public:
    XMLDocument* svg_document;		// The document being created.
    XMLElement*  svg_node;		// The svg node in avg_document
    XMLElement*  context;		// The context (group or svg) or 0
    SVGText*	 text_context;		// The current text context
    SVGPath_list_t path_list;		// List of all paths.
    SVGText_list_t text_list;		// List of all text elements
    
    ~SVGVisitor();
    SVGVisitor();


    bool VisitEnter(const XMLDocument& x);
    //bool VisitExit(const XMLDocument& x);
    bool VisitEnter(const XMLElement& x, const XMLAttribute* a);
    bool VisitExit(const XMLElement& x);
    //bool Visit(const XMLDeclaration& x);
    bool Visit(const XMLText& x);
    //bool Visit(const XMLComment& x);
    //bool Visit(const XMLUnknown& x);

    bool svg_enter(const XMLElement& x, const XMLAttribute* a);
    bool group_enter(const XMLElement& x, const XMLAttribute* a);
    bool text_enter(const XMLElement& x, const XMLAttribute* a);
    bool path_enter(const XMLElement& x, const XMLAttribute* a);

    bool text_exit(const XMLElement& x);

    void pop_context();

    static void add_name(const XMLElement& x, XMLElement* e);
    static bool add_attr(const XMLElement& x, XMLElement* e, const char* attr);

    bool parse_paths();

    void unparse_paths(ostream& os) const;
    
private:
    SVGVisitor(const SVGVisitor&);
    SVGVisitor& operator=(const SVGVisitor&);
};



#endif

