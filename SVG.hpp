//                              -*- Mode: C++ -*- 
// Copyright (C) 2026, Mats
// 
// File name       : SVG.hpp
// Description     : SVG tree of XML data.
// 
// Author          : Mats
// Created On      : Tue Nov 17 18:06:24 2026
// 
// Last Modified By: Mats
// Last Modified On: Sun Dec  6 15:12:17 2026
// Update Count    : 142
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
extern int opt_dt;				// Debug prints, transfoms.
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

#define LL() do{cout<<__PRETTY_FUNCTION__<<':'<<__LINE__<<endl;}while(0)
#define DLL() do{if(opt_dd)cout<<__PRETTY_FUNCTION__<<endl;}while(0)

#define PP(X) do{for(unsigned i=(X);i;--i)cout << "  ";}while(0)
#define DD(X) do{if(opt_dd)cout<<__PRETTY_FUNCTION__<<':'<<__LINE__<<" "<<#X<<"="<<X<<endl;}while(0)
#define DT(X) do{if(opt_dt)cout<<__PRETTY_FUNCTION__<<':'<<__LINE__<<" "<<#X<<"="<<X<<endl;}while(0)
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
// x' = a x + c y + e	X' = A*X
// y' = b x + d y + f
class SVGTrans {
public:
    double a;
    double b;
    double c;
    double d;
    double e;
    double f;

    SVGTrans() : a(1), b(0), c(0), d(1), e(0), f(0) {}

    SVGTrans& set_unit() {
	a = 1; b = 0; c = 0; d = 1; e = 0; f = 0; return *this;
    }
   SVGTrans& set_mat(double aa, double bb, double cc,
		      double dd, double ee, double ff ) {
	a = aa; b = bb; c = cc; d = dd; e = ee; f = ff; return *this;
    }
    SVGTrans& set_translate(double ee, double ff) {
	a = 1; b = 0; c = 0; d = 1; e = ee; f = ff; return *this;
    }
    SVGTrans& set_scale(double aa, double dd ) {
	a = aa; b = 0; c = 0; d = dd; e = 0; f = 0; return *this;
    }
    SVGTrans& set_rotate(double phi, double x, double y);
    SVGTrans& set_scew_x(double phi);
    SVGTrans& set_scew_y(double phi);
    bool      set( const char* t_str );

    SVGTrans& prepend(const SVGTrans& X); // this = X*this

    SVGPoint apply( const SVGPoint& p) const;

    ostream& cvs( ostream& os) const;
};

inline ostream& operator << (ostream& os, const SVGTrans& X) { return X.cvs(os); }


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

    const SVGNode* parent() const;
    SVGTrans parent_gtrans() const;
    
    XMLElement* e;
    bool is_visible;
};
inline ostream& operator<<(ostream& os, const SVGNode& n)
	{ return n.cvs(os); }


// -----------------------------------------------------------------------------
// Metastructure



// SVG Group
class SVGGroup : public SVGNode {
public:
    SVGGroup( XMLElement* ee=0 ) : SVGNode(ee), is_layer(false),
				   trans(), gtrans() {};
    virtual SVGGroup* to_group() { return this; }
    int parse_transform();
    bool is_layer;
    SVGTrans trans;			// Node transformation
    SVGTrans gtrans;			// Global trans, using parents gtrans!
};


// SVG Path
class SVGPath : public SVGNode {
public:
    SVGPath( XMLElement* ee=0 )
	: SVGNode(ee), name(), trans(), gtrans(),
	  point_list(),bb_min(),bb_max() {};
    virtual SVGPath* to_path()   { return this; }
    virtual ostream& cvs(ostream& os) const;

    int parse_d();			// Parse the "d" attribute.
    int parse_transform();		// Apply transformations.
    void calc_bb();			// Calculate bounding box.

    int transform( const SVGTrans& T );	// Apply transformation to points.

    ostream& unparse(ostream& os) const;
    
    string		name;
    SVGTrans		trans;
    SVGTrans		gtrans;		// Global trans, using parents gtrans!
    SVGPointList_t	point_list;
    SVGPoint		bb_min;
    SVGPoint		bb_max;
};


// SVG Text, 
class SVGText : public SVGNode {
public:
    typedef enum {
	TT_Unknown = 0,
	TT_None,
	TT_Code,
	TT_Settings,
	TT_MAX
    } SVGTextType_t;
    
    StrList str_list;
    SVGTextType_t type;
    
    SVGText( XMLElement* ee=0 ) : SVGNode(ee), str_list(), type(TT_Unknown) {};
    virtual SVGText* to_text()   { return this; }
    
    void classify();			// Set type attribute.
    bool do_settings(SVGSvg& svg);	// Handle settings
    bool do_code(SVGSvg& svg);		// Handle code
};


// A list of paths.
typedef deque<SVGPath*> SVGPath_list_t;
void erase( SVGPath_list_t& pl);	// Delete contents
ostream& cvs(const SVGPath_list_t& pl, ostream& os);
inline ostream& operator<<(ostream& os, const SVGPath_list_t& pl)
	{ return cvs(pl,os); }

typedef deque<SVGText*> SVGText_list_t;
void erase( SVGText_list_t& tl);	// Delete contents


// SVG Top class
class SVGSvg : public SVGNode {
public:
    ~SVGSvg();
    SVGSvg( XMLElement* ee=0 ) : SVGNode(ee), width(0), height(0),
				 origin(OT_SVG), path_list(), text_list(),
				 trans() {}
    virtual SVGSvg* to_svg()     { return this; }

    // Set page data.
    void set_page();
    
    // Settings handling.
    bool set( const string& tag, const string& val ); 
    bool set_origin( const string& tag, const string& val );

    bool apply_transforms();

    bool handle_metavar(const string& var, const string& arg, string& val)const;
    bool handle_metavar_X( const string& arg, string& val, const char* x )const;
    bool handle_metavar_min2zero( const string& arg, string& val ) const;
    bool handle_metavar_max2zero( const string& arg, string& val ) const;
    bool handle_metavar_com2zero( const string& arg, string& val ) const;

    const SVGPath*	get_path( const string& name ) const;

    bool parse_texts();

    void unparse_paths(ostream& os) const;
    void unparse(ostream& os) const;

    
    double width;
    double height;

    typedef enum {
	OT_SVG = 0,
	OT_Scad,
	IT_MAX
    } Origin_t;
    Origin_t origin;
    
    SVGPath_list_t path_list;		// List of all paths.
    SVGText_list_t text_list;		// List of all text elements

    SVGTrans trans;			// Top level transformation.
};

// -----------------------------------------------------------------------------

class SVGVisitor : public XMLVisitor {
public:
    XMLDocument* svg_document;		// The document being created.
    XMLElement*  svg_node;		// The svg node in avg_document
    XMLElement*  context;		// The context (group or svg) or 0

    SVGSvg*	   svg;			// The top SVG element
    SVGText*	   text_context;	// The current text context traversed
    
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

    bool apply_transforms()	{ return svg->apply_transforms(); }

    bool parse_texts()		{ return svg->parse_texts(); }

    void unparse_paths(ostream& os) const { return svg->unparse_paths(os); }
    void unparse(ostream& os) const	  { return svg->unparse(os); }
    
private:
    SVGVisitor(const SVGVisitor&);
    SVGVisitor& operator=(const SVGVisitor&);
};



#endif

