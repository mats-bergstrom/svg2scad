//                              -*- Mode: C++ -*- 
// Copyright (C) 2026, Mats
// 
// File name       : svg2scad.cpp
// Description     : Create openscad files from paths in an svg
// 
// Author          : Mats
// Created On      : Sun Jan 11 21:02:01 2026
// 
// Last Modified By: Mats
// Last Modified On: Sat Dec  5 17:28:46 2026
// Update Count    : 634
// 


#include <fstream>
#include "SVG.hpp"


// -----------------------------------------------------------------------------
// Misc Globals

int opt_d = 0;				// Debug prints.
int opt_dd = 0;				// Debug prints, trace.
int opt_dt = 0;				// Debug prints related to transf.
int opt_v = 0;				// Verbose mode.
int opt_fixme = 0;			// Print FIXMEs.
int opt_t = 0;				// Save intermediate trees

double opt_dL = 1.0;
double opt_dR = 0.1;			// Points are equal if |x-y|<dR




// -----------------------------------------------------------------------------

// TODO: Proper argument handling.

string argv0;

void
do_help()
{
    cout << argv0 << "[-h][-d][-v][-t] <input>" << endl
	 << "\t-h		Print help. (This message)." << endl
	 << "\t-d		Turn on debug prints." << endl
	 << "\t-dd		Turn on debug prints, trace." << endl
	 << "\t-dt		Turn on debug prints, transforms." << endl
	 << "\t-t		Save intermediate trees" << endl
	 << "\t-v		Turn on verbose mode." << endl
	 << "\t-dL <val>	Step in curves, default = 1.0" << endl;
}

int
main(int argc, const char** argv)
{
    XMLDocument doc;
    XMLError err;

    argv0 = *argv;
    ++argv;
    --argc;

    while ( argc ) {
	int n = 0;
	string arg( *argv );

	if ( !arg.compare("-h") ) {
	    do_help();
	    n = 1;
	    exit( EXIT_SUCCESS );
	}
	else
	if ( !arg.compare("-d") ) {
	    opt_d = 1;
	    opt_v = 1;
	    n = 1;
	}
	else
	if ( !arg.compare("-dd") ) {
	    opt_dd = 1;
	    opt_v = 1;
	    n = 1;
	}
	else
	if ( !arg.compare("-dt") ) {
	    opt_dt = 1;
	    n = 1;
	}
	else
	if ( !arg.compare("-v") ) {
	    opt_v = 1;
	    n = 1;
	}
	else
	if ( !arg.compare("-t") ) {
	    opt_t = 1;
	    n = 1;
	}

	else
	if ( !arg.compare("-dL") ) {
	    if ( argc < 2 ) {
		cout << "Error: Argument for option -dL missing!" << endl;
		do_help();
		exit( EXIT_FAILURE );
	    }
	    opt_dL = strtod(argv[1],0);
	    if ( opt_dL <= 0 ) {
		cout << "Error: Incvvalid argument for option -dL missing!"
		     << endl;
		do_help();
		exit( EXIT_FAILURE );
	    }
	    n = 2;
	}

	else
	if ( **argv == '-' ) {
	    cout << "Invalid option: " << *argv << endl;
	    do_help();
	    exit( EXIT_FAILURE );
	}
	
	if ( !n )
	    break;
	argv += n;
	argc -= n;
    };

    if ( !argc ) {
	cout << "Input file missing." << endl;
	do_help();
	exit(EXIT_FAILURE);
    }

    string ifname( *argv );
    string ofname;
    string tfname;
    
    // Remove any initial path components
    size_t i = ifname.rfind( '/' );
    if ( i != string::npos ) {
	ofname = ifname.substr(i+1);
    }
    else {
	ofname = ifname;
    }
    // Remove any trailing ".svg"
    i = ofname.rfind(".svg");
    if ( i != string::npos ) {
	if ( i + 4 == ofname.length() ) {
	    ofname.resize( i );
	}
    }
    tfname = ofname;
    ofname += ".scad";
    
    
    if ( opt_d ) {
	cout << "Loading:" << ifname << endl;
	cout << "Output :" << ofname << endl;
	if ( opt_t )
	    cout << "Tree: " << tfname << endl;
    }

    // Read the input file
    err = doc.LoadFile( ifname.c_str() );
    if ( opt_d ) {
	cout<< "err = " << err << endl;
    }


    if (opt_d )
	cout << "doc==================================================="
	     << endl;

    SVGVisitor svg_visitor;
    int rv;

    // Build the initial svg tree
    rv = doc.Accept(&svg_visitor);

    if ( opt_d )
	cout << "======================================================"
	     << endl;

    if ( !svg_visitor.svg_document ) {
	cout << "No document.  Empty input file?" << endl;
	return 0;
    }

    // Handle texts
    svg_visitor.parse_texts();

    // Transform paths.
    svg_visitor.apply_transforms();
    
    // Print the xml tree.
    if ( opt_t ) {
	string t1n = tfname;
	t1n += ".1.xml";
	svg_visitor.svg_document->SaveFile( t1n.c_str() );
    }

    // Print a list of the paths
    if ( opt_d ) {
	cout << "Paths:" << endl
	     << svg_visitor.svg->path_list << endl;
 	cout << "======================================================"
	     << endl;
    }
    else
    if ( opt_v ) {
	SVGPath_list_t::const_iterator p = svg_visitor.svg->path_list.begin();
	SVGPath_list_t::const_iterator p_end = svg_visitor.svg->path_list.end();
	while ( p != p_end ) {
	    const SVGPath* x = *p;
	    cout << "Path: " << x->name
		 << " \t" << x->point_list.size() << " points."
		 << " \t BBox: [" << x->bb_min << x->bb_max << "] "
		 << ( x->is_visible ? "\tvisible." : "\tNot visible." )
		 << endl;
	    ++p;
	}
    }



    // Unparse contents
    // .. for now just dump paths to the default output file
    do {
	ofstream ofs;
	ofs.open( ofname );
	svg_visitor.unparse( ofs );
	ofs.close();
    } while(0);
    

    
    return 0;
}
