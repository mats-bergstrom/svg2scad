//                              -*- Mode: C++ -*- 
// Copyright (C) 2026, Mats
// 
// File name       : SVGText.cpp
// Description     : Text handling
// 
// Author          : Mats
// Created On      : Mon Nov 30 18:03:04 2026
// 
// Last Modified By: Mats
// Last Modified On: Sat Dec  5 17:22:39 2026
// Update Count    : 29
// 


#include "SVG.hpp"

#include "str.hpp"

#include <sstream>



void
SVGText::classify()
{
    // Parse the text objects

    DD( type );
    DD( is_visible );

    if ( type != TT_Unknown )
	return;
    if ( !is_visible )
	return;

    while ( !str_list.empty() ) {
	string& s = str_list.front();
	DD( s );

	if ( s.empty() ) {
	    str_list.pop_front();
	}

	else
	if ( s == "$code" ) {
	    type = TT_Code;
	    str_list.pop_front();
	    break;
	}
	else
	if ( s == "$settings" ) {
	    type = TT_Settings;
	    str_list.pop_front();
	    break;
	}

	else {
	    type = TT_None;
	    break;
	}
    }

    const char* tval = "Unknown";
    switch ( type ) {
    case TT_None:	tval = "None";		break;
    case TT_Code:	tval = "Code";		break;
    case TT_Settings:	tval = "Settings";	break;
    default:		tval = "*BAD*";		break;
    }

    set_attribute( "type", tval );

    DD( type );

}



bool
SVGText::do_settings(SVGSvg& svg)
{
    // Loop through all the string fragments
    StrList::const_iterator i     = str_list.begin();
    StrList::const_iterator i_end = str_list.end();
    while ( i != i_end ) {
	string str = *i;

	// Remove any comments
	size_t pos = str.find("//");
	if ( pos != string::npos ) {
	    str.erase(pos);
	}

	// chomp
	StrList::chomp(str);

	// Find Tag Values
	TagValMarker tvm;
	bool b = tvm.find( str );
	while ( b ) {
	    // Extract tag and value
	    string tag = str.substr(tvm.t0_pos, (tvm.t1_pos-tvm.t0_pos)+1 );
	    string val = str.substr(tvm.v0_pos, (tvm.v1_pos-tvm.v0_pos)+1 );

	    // Handle the setting.
	    bool ok = svg.set(tag,val);
	    if ( !ok ) {
		cout << "Bad setting: \""
		     << tag << "\" \""
		     << val << "\"" << endl
		     << "line: \"" << *i << "\"" << endl;
		return false;
	    }
	    DD(ok);
	    // Remove the tag val and find the next
	    str.erase(0,tvm.v1_pos+1);
	    b = tvm.find( str );
	}
	
	++i;
    }
    return true;
}



const SVGPath*
SVGSvg::get_path( const string& name ) const
{
    SVGPath_list_t::const_iterator i = path_list.begin();
    SVGPath_list_t::const_iterator i_max = path_list.end();
    while ( i != i_max ) {
	if ( (*i)->name == name ) {
	    return (*i);
	}
	++i;
    }
    return 0;
}


bool
SVGSvg::handle_metavar_X( const string& arg, string& val, const char* x ) const
{
    const SVGPath* path = get_path( arg );
    if ( !path )
	return false;

    val  = path->name;
    val += x;
    return true;
}

static void
str_translate(string& str, double x, double y, double z)
{
    ostringstream oss;
    oss << "translate([" << x << ',' << y << ',' << z << "])";
    str = oss.str();
}

bool
SVGSvg::handle_metavar_min2zero( const string& arg, string& val ) const
// $min2zero(path) --> translate([-x_min,-y_min,0])
{
    const SVGPath* path = get_path( arg );
    if ( !path )
	return false;

    str_translate( val, -path->bb_min.x, -path->bb_min.y, 0);

    return true;
}

bool
SVGSvg::handle_metavar_max2zero( const string& arg, string& val ) const
// $min2zero(path) --> translate([-x_min,-y_min,0])
{
    const SVGPath* path = get_path( arg );
    if ( !path )
	return false;

    str_translate( val, -path->bb_max.x, -path->bb_max.y, 0);

    return true;
}


bool
SVGSvg::handle_metavar_com2zero( const string& arg, string& val ) const
// $min2zero(path) --> translate([-x_min,-y_min,0])
{
    const SVGPath* path = get_path( arg );
    if ( !path )
	return false;

    double x = (path->bb_max.x + path->bb_min.x)/2;
    double y = (path->bb_max.y + path->bb_min.y)/2;
    
    str_translate( val, -x, -y, 0);

    return true;
}



bool
SVGSvg::handle_metavar( const string& var, const string& arg, string& val) const
{
    if ( ! var.compare("path") ) return handle_metavar_X(arg,val,"_path");
    if ( ! var.compare("min") )  return handle_metavar_X(arg,val,"_min");
    if ( ! var.compare("max") )  return handle_metavar_X(arg,val,"_max");

    if ( ! var.compare("min2zero") ) 	return handle_metavar_min2zero(arg,val);
    if ( ! var.compare("max2zero") ) 	return handle_metavar_max2zero(arg,val);
    if ( ! var.compare("com2zero") ) 	return handle_metavar_com2zero(arg,val);

   return false;
}



bool
SVGText::do_code(SVGSvg& svg)
{
    // Loop through all the string fragments
    StrList::iterator i     = str_list.begin();
    StrList::iterator i_end = str_list.end();
    while ( i != i_end ) {
	MetaVariableMarker mvm;
	bool b;
	do {
	    string& str = *i;
	    b = mvm.find( str );
	    //cout << '"' << *i << '"';
	    if ( b ) {
		//cout << " : " << mvm;

		string var = str.substr( mvm.d_pos+1, (mvm.l_pos-mvm.d_pos-1) );
		string arg = str.substr( mvm.l_pos+1, (mvm.r_pos-mvm.l_pos-1) );

		//cout << " : \"" << var << "\" \"" << arg << '"';

		string val;
		bool valid = svg.handle_metavar( var, arg, val );
		if ( !valid ) {
		    cout << "Warning: Invalid metavaraible in \""
			 << str << '"' << endl;
		    //cout << " INVALID!";
		    break;
		}
		else {
		    //cout << "= \"" << val << '"' << endl;

		    // Replace the metavar with new value
		    str.replace( mvm.d_pos, mvm.r_pos+1-mvm.d_pos, val );
		    //cout << '"' << str << '"';
		}
	    }
	//cout << endl;
	} while(b);
	++i;
    }
    return true;
}
