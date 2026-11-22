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
// Last Modified On: Sat Nov 21 17:00:23 2026
// Update Count    : 610
// 


#include <fstream>
#include "SVG.hpp"


// -----------------------------------------------------------------------------
// Misc Globals

int opt_d = 0;				// Debug prints.
int opt_dd = 0;				// Debug prints, trace.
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

    // Parse the d-attribute of the paths.
    svg_visitor.parse_paths();
    if ( opt_t ) {
	string t1n = tfname;
	t1n += "-1.xml";
	svg_visitor.svg_document->SaveFile( t1n.c_str() );
    }
    if ( opt_d ) {
	cout << "Paths:" << endl
	     << svg_visitor.path_list << endl;
 	cout << "======================================================"
	     << endl;
    }


    // Unparse contents
    // .. for now just dump paths to the default output file
    do {
	ofstream ofs;
	ofs.open( ofname );
	svg_visitor.unparse_paths( ofs );
	ofs.close();
    } while(0);
    
#if 0

    ofstream ofs;
    ofs.open( ofname );
    if ( ofs.rdstate() & ofstream::failbit ) {
	cerr << "Failed to open " << ofname << endl;
	exit( EXIT_FAILURE );
    }

    rv = the_s2s->unparse( ofs );
    ofs.close();

#endif
    
    return 0;
}
