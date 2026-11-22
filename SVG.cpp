//                              -*- Mode: C++ -*- 
// Copyright (C) 2026, Mats
// $Id$
// 
// File name       : SVG.cpp
// Description     : SVG tree
// 
// Author          : Mats
// Created On      : Tue Nov 17 16:34:48 2026
// 
// Last Modified By: Mats
// Last Modified On: Sun Nov 22 15:13:55 2026
// Update Count    : 93
// Status          : $State$
// 
// $Locker$
// $Log$
// 

#include "SVG.hpp"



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
      context(0), text_context(), path_list(), text_list()
{
    svg_document = new XMLDocument();
    DLL();
}



SVGVisitor::~SVGVisitor()
{
    DLL();
    if ( svg_document )
	free( svg_document );
    svg_document = 0;
    svg_node = 0;
    text_context = 0;
    erase(path_list);
    erase(text_list);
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
#if 0
    svg_node = new SVGSvg( e );
    e->SetUserData( svg_node );
#endif
    context = e;
    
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
#if 0
    SVGGroup* g = new SVGGroup( e );
    e->SetUserData( g );
#endif
    context = e;

    // Extract relevant attributes
    add_name(x,e);
    add_attr(x,e,"inkscape:groupmode");
    add_attr(x,e,"transform");

    // Visibility
    bool is_visible = get_visibility(x);
    e->SetAttribute( "visible", is_visible?"true":"false");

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
    path_list.push_back(p);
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
    text_list.push_back( p );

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
	StrList::const_iterator i = text_context->str_list.begin();
	StrList::const_iterator i_end = text_context->str_list.end();
	string str("\n");
	while ( i != i_end ) {
	    str += *i;
	    str += "\n";
	    ++i;
	}
	text_context->e->SetText( str.c_str() );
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
SVGVisitor::parse_paths()
{
    SVGPath_list_t::const_iterator i     = path_list.begin();
    SVGPath_list_t::const_iterator i_end = path_list.end();
    while ( i != i_end ) {
	int n =	(*i)->parse();
	//	if ( n < 0 )	    return false;
	DD(n);
	++i;
    }
    return true;
}


void
SVGVisitor::unparse_paths(ostream& os) const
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



void
SVGNode::set_attribute(const char* attr, const char* val)
{
    if ( e ) {
	e->SetAttribute( attr, val );
    }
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
