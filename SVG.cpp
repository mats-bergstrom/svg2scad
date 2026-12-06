//                              -*- Mode: C++ -*- 
// Copyright (C) 2026, Mats
// $Id$
// 
// File name       : SVG.cpp
// Description     : SVG tree
// 
// Author          : Mats
// Created On      : Tue Nov 17 18:34:48 2026
// 
// Last Modified By: Mats
// Last Modified On: Sun Dec  6 15:41:07 2026
// Update Count    : 172
// Status          : $State$
// 
// $Locker$
// $Log$
// 

#include "SVG.hpp"

#include <sstream>

bool
get_visibility(const XMLElement& x)
{
    // attribute display="none" --> hidden
    // attribute display="inherit" --> complex, IGNORE for now!
    // attribute visibility="hidden" --> hidden
    // attribute style contains "display:none" -->hidden
    bool val = true;
    const char* s;

    DD( x.Name() );
    s = x.Attribute("inkscape:label");
    if ( !s ) s = x.Attribute("id");
    DD( s );

    
    // Check element itself.
    if ( val ) {
	s = x.Attribute("style");
	if ( s ) {
	    string style(s);
	    if ( style.find("display:none") != string::npos )
		val = false;
	}
    }
    if ( val ) {
	s = x.Attribute("display");
	if ( s ) if ( !strcmp(s,"none") ) val = false;
    }
    if ( val ) {
	s = x.Attribute("visibility");
	if ( s ) if ( !strcmp(s,"hidden") ) val = false;
    }


    // Check upwards, but only group
    if ( val ) {
	const XMLNode* pnode = x.Parent();
	if ( pnode ) {
	    const XMLElement* pelem = pnode->ToElement();
	    if ( pelem ) {
		string name = pelem->Name();
		if ( name == "g" ) {
		    val = get_visibility( *pelem );
		}
	    }
	}
    }

    DD( val );

    return val;
}



SVGVisitor::SVGVisitor()
    : XMLVisitor(), svg_document(0), svg_node(0),
      context(0), svg(0), text_context() //, path_list(), text_list()
{
    svg_document = new XMLDocument();
    DLL();
}



SVGVisitor::~SVGVisitor()
{
    DLL();
    if ( svg_document )
	free( svg_document );
    free( svg );
    svg_document = 0;
    svg_node = 0;
    text_context = 0;
}


bool
SVGVisitor::VisitEnter(const XMLDocument& x)
{
    DLL();
    return true;
}



bool
SVGVisitor::VisitEnter(const XMLElement& x, const XMLAttribute* a)
{
    const char* name = x.Name();
    DD(name);

    // Handle SVG Elements
    if ( !strcmp("svg",name) ) {
	return svg_enter(x,a);
    }
    if ( !strcmp("g",name) ) {
	return group_enter(x,a);
    }
    if ( !strcmp("text",name) ) {
	return text_enter(x,a);
    }
    if ( !strcmp("tspan",name) ) {
	return true;
    }
    if ( !strcmp("path",name) ) {
	return path_enter(x,a);
    }

    // Ignore Elements
    if ( !strcmp("sodipodi:namedview",name) ||
	 !strcmp("defs",name) ) {
	return true;
    }
    
    return true;
}


bool
SVGVisitor::VisitExit(const XMLElement& x)
{
    const char* name = x.Name();
    DD(name);

    if ( !strcmp("svg",name) ) {
	pop_context();
    }
    if ( !strcmp("g",name) ) {
	pop_context();
    }
    if ( !strcmp("text",name) ) {
	text_exit(x);
	text_context = 0;
    }
    return true;
}



bool
SVGVisitor::Visit(const XMLText& x)
{
    DLL();
    if ( !text_context ) {
	cout << "WARNING: XMLText not in a text element!" << endl;
	return true;
    }
    const char* s = x.Value();
    if ( !s || !strlen(s) ) {
	text_context->str_list.push_back( "" );
    }
    else {
	text_context->str_list.push_back( s );
    }
    return true;
}


// -----------------------------------------------------------------------------

static void
add_gt_attr(XMLElement* e, const SVGTrans& t)
{
    if ( opt_t && opt_dt ) {
	ostringstream oss;
	oss <<  t;
	e->SetAttribute( "gtrans", oss.str().c_str() );
    }
}


bool
SVGVisitor::svg_enter(const XMLElement& x, const XMLAttribute* a)
{
    DLL();
    if ( svg_node ) {
	cout << "Duplicate svg element!  IGNORING REST" << endl;
	return false;
    }

    // Create the top svg node.
    XMLElement* e = svg_document->NewElement( "svg" );
    svg_document->InsertFirstChild( e );
    svg = new SVGSvg( e );

    e->SetUserData( (SVGNode*)svg );

    context = e;

    // Extract page data
    svg->set_page();
    
    // Extract relevant attributes
    add_attr(x,e,"width");
    add_attr(x,e,"height");
    add_attr(x,e,"transform");

    return true;
}



bool
SVGVisitor::group_enter(const XMLElement& x, const XMLAttribute* a)
{
    DLL();
    if ( !context ) {
	cout << "Element without context!" << endl;
	exit( EXIT_FAILURE );
    }

    // Create a group node
    XMLElement* e = svg_document->NewElement( "g" );
    context->InsertEndChild( e );

    SVGGroup* g = new SVGGroup( e );
    e->SetUserData( (SVGNode*)g );

    context = e;

    // Extract relevant attributes
    add_name(x,e);
    add_attr(x,e,"inkscape:groupmode");
    add_attr(x,e,"transform");

    // Visibility
    bool is_visible = get_visibility(x);
    e->SetAttribute( "visible", is_visible?"true":"false");

    // Extract transform attribute.
    g->parse_transform();

    // Get parent gtrans.
    SVGTrans T = g->parent_gtrans();
    g->gtrans = g->trans;
    g->gtrans.prepend(T);

    add_gt_attr( e, g->gtrans );

    return true;
}



bool
SVGVisitor::path_enter(const XMLElement& x, const XMLAttribute* a)
{
    DLL();
    if ( !context ) {
	cout << "Element without context!" << endl;
	exit( EXIT_FAILURE );
    }

    // Only include named paths
    const char* s = x.Attribute( "inkscape:label" );
    if ( !s )
	return true;

    // Create a path node
    XMLElement* e = svg_document->NewElement( "path" );
    context->InsertEndChild( e );
    SVGPath* p = new SVGPath( e );
    svg->path_list.push_back(p);
    p->name = s;

#if 0
    e->SetUserData( p );
#endif
    
    // Extract relevant attributes
    add_name(x,e);
    add_attr(x,e,"d");
    add_attr(x,e,"transform");

    // Visibility
    bool is_visible = get_visibility(x);
    e->SetAttribute( "visible", is_visible?"true":"false");

    // Extract d-attribute and create the path point list.
    p->parse_d();

    // Extract transform attribute.
    p->parse_transform();

    // Get parent gtrans.
    SVGTrans T = p->parent_gtrans();
    p->gtrans = p->trans;
    p->gtrans.prepend(T);

    add_gt_attr( e, p->gtrans );

    return true;
}



bool
SVGVisitor::text_enter(const XMLElement& x, const XMLAttribute* a)
{
    DLL();
    if ( !context ) {
	cout << "Element without context!" << endl;
	exit( EXIT_FAILURE );
    }

    // Create a text node
    XMLElement* e = svg_document->NewElement( "text" );
    context->InsertEndChild( e );
    SVGText* p = new SVGText( e );
    text_context = p;
    svg->text_list.push_back( p );

    // Extract relevant attributes
    add_name(x,e);

    // Visibility
    bool is_visible = get_visibility(x);
    e->SetAttribute( "visible", is_visible?"true":"false");

    
    return true;
}



bool
SVGVisitor::text_exit(const XMLElement& x)
{
    // Populate the XMLElement in the built-up tree with the string list.
    if ( !text_context ) {
	cout << "ERROR: exit text with no context!" << endl;
    }
    if ( !text_context->e ) {
	cout << "ERROR: exit text with no XML tree element!" << endl;
    }
    if ( !text_context->str_list.empty() ) {
	// Add all the text fragments as the text body of the XML text element
	StrList::const_iterator i = text_context->str_list.begin();
	StrList::const_iterator i_end = text_context->str_list.end();
	string str("\n");
	while ( i != i_end ) {
	    str += *i;
	    str += "\n";
	    ++i;
	}
	text_context->e->SetText( str.c_str() );

	// Chomp all strings in the str_list.
	text_context->str_list.chomp();

	// Clear text context.
	text_context = 0;
    }
    return true;
}



bool
SVGVisitor::add_attr(const XMLElement& x, XMLElement* e, const char* attr)
{
    if ( !e )
	return false;
    if ( !attr )
	return false;
    const char* s;
    s = x.Attribute( attr );
    if ( !s )
	return false;
    e->SetAttribute( attr, s );
    return true;
}



void
SVGVisitor::add_name(const XMLElement& x, XMLElement* e)
{
    if ( e ) 
	if ( !add_attr(x,e,"inkscape:label" ) )
	    add_attr(x,e,"id");
}



void
SVGVisitor::pop_context()
{
    if ( context ) {
	const XMLNode* p = context->Parent();
	if ( p ) {
	    const XMLElement* e = p->ToElement();
	    if ( e ) {
		context = (XMLElement*)e;
	    }
	}
    }
}






bool
SVGSvg::apply_transforms()
{
    SVGPath_list_t::const_iterator i     = path_list.begin();
    SVGPath_list_t::const_iterator i_end = path_list.end();
    while ( i != i_end ) {
	int n =	(*i)->transform( trans );
	if ( n < 0 )
	    return false;
	DD(n);
	++i;
    }
    return true;
}



void
SVGSvg::unparse_paths(ostream& os) const
{
    SVGPath_list_t::const_iterator i     = path_list.begin();
    SVGPath_list_t::const_iterator i_end = path_list.end();
    os << endl
       << "// Paths ------------------------ " << endl;
    
    while ( i != i_end ) {
	(*i)->unparse(os);
	++i;
    }
}



bool
SVGSvg::parse_texts()
{
    SVGText_list_t::const_iterator i     = text_list.begin();
    SVGText_list_t::const_iterator i_end = text_list.end();

    // Classify $code or $settings or ignored.
    while ( i != i_end ) {
	(*i)->classify();
	++i;
    }

    // Go through all settings
    i     = text_list.begin();
    while ( i != i_end ) {
	if ( (*i)->type == SVGText::TT_Settings )
	    (*i)->do_settings(*this);
	++i;
    }

    i     = text_list.begin();
    while ( i != i_end ) {
	if ( (*i)->type == SVGText::TT_Code )
	    (*i)->do_code(*this);
	++i;
    }

    //    i_end = text_list.end();
    
    return true;
}



void
SVGSvg::unparse(ostream& ost) const
// Unparse to one file, as in previous versions.
{
    // Start with the SVG

    ost << "// Generated by svg2scad. "
	<< "(https://github.com/mats-bergstrom/svg2scad)." << endl
#if 1
	<< "// Compiled:" << __DATE__ << ' ' << __TIME__ << endl
#endif
	<< endl;

    if ( opt_d ) {
	ost << "// SVG Data"		<< endl
	    << "// width  = " << width	<< endl
	    << "// height = " << height	<< endl
	    << "// origin = " << origin << " {0=SVG,1=Scad}" <<endl
	    << endl;
    }

    

    ost << "// Path elements" << endl;
    
    SVGPath_list_t::const_iterator i     = path_list.begin();
    SVGPath_list_t::const_iterator i_end = path_list.end();
    ost << endl
       << "// Paths ------------------------ " << endl;
    
    while ( i != i_end ) {
	if ( (*i)->is_visible )
	    (*i)->unparse(ost);
	++i;
    }

    ost << endl
	<< endl;

    SVGText_list_t::const_iterator ti     = text_list.begin();
    SVGText_list_t::const_iterator ti_end = text_list.end();
    while ( ti != ti_end ) {
	SVGText* t = *ti;
	if ( t->is_visible ) {
	    if ( t->type == SVGText::TT_Code ) {
		ost << "// Code element " << endl
		    << t->str_list
		    << endl
		    << endl;
	    }
	}
	++ti;
    }
    
}



void
SVGNode::set_attribute(const char* attr, const char* val)
{
    if ( e ) {
	DD(attr);
	DD(val);
	e->SetAttribute( attr, val );
    }
}



const SVGNode*
SVGNode::parent() const
{
    SVGNode* n = 0;
    do {
	if ( !e )
	    break;

	XMLNode* p = e->Parent();
	if ( !p )
	    break;

	void* vp = p->GetUserData();
	if ( !vp )
	    break;
	
	n = (SVGNode*)vp;
    }
    while (0);

    return n;
}


SVGTrans
SVGNode::parent_gtrans() const
{
    SVGTrans T;
    SVGNode* pn = (SVGNode*)parent();
    while ( pn ) {
	const SVGGroup* g = pn->to_group();
	if ( g ) {
	    T = g->gtrans;
	    break;
	}
	const SVGPath* p = pn->to_path();
	if ( p ) {
	    T = p->gtrans;
	    break;
	}
	break;
    }
    return T;
}



void
erase( SVGPath_list_t& pl)
{
    while ( !pl.empty() ) {
	SVGPath* x = pl.front();
	pl.pop_front();
	if ( x )
	    delete x;
    }    
}



void
erase( SVGText_list_t& tl)
{
    while ( !tl.empty() ) {
	SVGText* x = tl.front();
	tl.pop_front();
	if ( x )
	    delete x;
    }
}



ostream&
cvs(const SVGPath_list_t& pl, ostream& os)
{
    SVGPath_list_t::const_iterator i     = pl.begin();
    SVGPath_list_t::const_iterator i_end = pl.end();
    while ( i != i_end ) {
	os << **i << endl;
	++i;
    }
    return os;
}


ostream& SVGPath::cvs(ostream& os) const
{
    os << "SVGPath{"
       << "name=" << '"' << name << '"'  
       << "}";
    return os;
}


bool
SVGSvg::set_origin( const string& tag, const string& val)
{
    bool rv = (tag.compare("origin") == 0);
    if ( rv ) {
	if ( !val.compare("svg") )	 { origin = OT_SVG; }
	else if ( !val.compare("scad") ) { origin = OT_Scad; }
	else {
	    rv = false;
	}
	DD( origin );
    }
    switch ( origin ) {
    default:
	trans.set_unit();
	break;
    case OT_Scad:
	trans.set_mat( 1,0, 0,-1, 0,height );
	break;
    };
    
    return rv;
}


bool
SVGSvg::set( const string& tag, const string& val)
{
    // Handle the setting.
    bool rv = false;
    
    if ( opt_d ) {
	cout << "Setting: " << '"' << tag << '"'
	     <<       " : " << '"' << val << '"' << endl;
    }

    rv = set_origin(tag,val);
    DD(rv);
    return rv;
}


SVGSvg::~SVGSvg()
{
    erase(path_list);
    erase(text_list);
}



static bool
get_length(const char* s, const char* name, double& val)
{
    char* e;
    double v = strtod( s, &e );
    if ( e == s ) {
	cout << "Warning: " << name << " attribute missing!" << endl;
	return false;
    }
    if ( *e ) {				  // possible unign trailing
	if ( !strncmp(e,"mm",2))	{/* EMPTY */}
	else if ( !strncmp(e,"cm",2) )	{ val /= 10; }
	else if ( !strncmp(e,"dm",2) )	{ val /= 100; }
	else if ( !strncmp(e,"m",1) )	{ val /= 1000; }
	else if ( !strncmp(e,"inch",4) ){ val *= 2.54; }
	else {
	    cout << "Warning: Unsupported unit of " << name
		 << " attribute value." << endl;
	}
    }
    val = v;
    return true;
}


void
SVGSvg::set_page()
{
    // For now ignore multi-page.
    
    double val;
    const char* s;
    bool b;
    
    if ( !e ) {
	cout << "Error: SVG element missing!" << endl;
	abort();
    }

    // Get Height
    val = 297;				// Default.
    s = e->Attribute( "height" );
    if ( s ) {
	b = get_length(s,"height", val);
    }
    height = val;

    // Get Width
    val = 210;				// Default.
    s = e->Attribute( "width" );
    if ( s ) {
	b = get_length(s,"width", val);
    }
    width = val;
}
