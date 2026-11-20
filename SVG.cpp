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
// Last Modified On: Fri Nov 20 15:45:05 2026
// Update Count    : 58
// Status          : $State$
// 
// $Locker$
// $Log$
// 

#include "SVG.hpp"



SVGVisitor::SVGVisitor()
    : XMLVisitor(), svg_document(0), svg_node(0), context(0), path_list()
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
    erase(path_list);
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
#if 0
    if ( !strcmp("tspan",name) ) {
	return true;
    }
#endif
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

    return true;
}



bool
SVGVisitor::Visit(const XMLText& x)
{
    DLL();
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
#if 0
    SVGText* p = new SVGText( e );
    e->SetUserData( p );
#endif
    
    // Extract relevant attributes
    add_name(x,e);
    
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
