/*******************************************************************************
 *  Main module
 *  
 *  © 2020—2026, Sauron
 ******************************************************************************/

#include <cstring>
#include <iostream>
#include "REUtils.hpp"
#include "StringUtils.hpp"
#include "TypeRegistration.hpp"

using namespace upp;
using std::cerr;
using std::cout;
using std::endl;
using std::string;
using std::vector;

extern void extractAndroidImage(BinaryReader &is, const string &filename);
extern void extractChromiumPackage(BinaryReader &is, const string &outDir);
extern void extractFirmware(BinaryReader &is, const string &outDir, Indent indent=Indent());
extern void extractSymbianImage(BinaryReader &is, const string &outDir, Indent indent=Indent());
extern void extract5500FileSystem(BinaryReader &is, const string &outDir, Indent indent=Indent());
extern size_t findExtract(BinaryReader &is, const string &format, const string &outDir);

int main(int argc, char** argv) {
    try {
        if (argc == 1)
            throw "no path specified";
        
        string output=".";
        string type;
        vector<const char *> files;
        bool printFileTypes=false;
        bool verbose=false;
        unsigned char mode=0;
        int status=0;
        
        for (int i=1; i<argc; i++) {
            const char * arg=argv[i];
            
            if (arg[0]) {
                if (arg[0]=='-') {
                    for (const char * i=arg; *i; i++) {
                        char c=*i;
                        if (c=='h')
                            cout << "not supported\n";
                        else if (c=='l')
                            printFileTypes=true;
                        else if (c=='o')
                            mode=1;
                        else if (c=='t')
                            mode=2;
                        else if (c=='v')
                            verbose=true;
                    }
                }
                else if (mode==1) {
                    output=arg;
                    mode=0;
                }
                else if (mode==2) {
                    type=arg;
                    mode=0;
                }
                else
                    files.emplace_back(arg);
            }
        }
        
        if (printFileTypes) {
            cerr << "Supported file types: ";
            auto list=TypeRegistration::list();
            for (auto i=list.begin(); i!=list.end(); ++i)
                cerr << "\e[32m" << *i << "\e[0m ";
            cerr << endl;
        }
        
        for (auto i=files.begin(); i!=files.end(); ++i) {
            const char * filename=*i;
            
            try {
                File file(filename);
                BinaryReader is(file);
                
                if (verbose)
                    cout << "[" << filename << "]\n";
                
                if (type.empty()) {
                    if (endsWith(filename, ".android")) {
                        // Android sparse image
                        extractAndroidImage(is, filename);
                    }
                    else if (endsWith(filename, ".img")) {
                        // Symbian flash image
                        extractSymbianImage(is, output.empty()?"flash":output);
                    }
                    else {
                        auto extract=TypeRegistration::resolve(is, filename);
                        if (extract)
                            extract(is, output);
                        else
                            cerr << filename << ": cannot determine file type" << endl;
                    }
                }
                else if (type[0]=='@') {
                    // Find and extract files
                    size_t retval=findExtract(is, type.substr(1), output);
                    if (retval==string::npos) {
                        cerr << "File type " << type.substr(1) << " is not " <<
                            "supported. See source code for supported types. " <<
                            endl;
                    }
                    else
                        cerr << "Extracted files: " << retval << endl;
                }
                else {
                    // Backend name was explicitly specified via the command line
                    auto extract=TypeRegistration::get(type);
                    if (extract)
                        extract(is, output);
                    else {
                        cerr << "Backend `" << type << "` does not exist. Try `" <<
                            argv[0] << " -l` to list all backends." << endl;
                    }
                }
            }
            catch (const EOFException &ee) {
                cerr << filename << ": error: premature end of file or block" << endl;
                status=1;
            }
            catch (const char * error) {
                cerr << filename << ": error: " << error << endl;
                status=1;
            }
            catch (const std::string &error) {
                cerr << filename << ": error: " << error << endl;
                status=1;
            }
            catch (const std::exception &e) {
                cerr << filename << ": error: " << e.what() << endl;
                status=1;
            }
        }
        
        return status;
    }
    catch (...) {
        cerr << argv[0] << ": unhandled exception" << endl;
        return 2;
    }
}
