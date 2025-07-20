/*******************************************************************************
 *  ArchiCAD library cache file unpacker
 *  
 *  © 2025, Sauron <unpacker@saur0n.science>
 ******************************************************************************/

#include <iostream>
#include "REUtils.hpp"
#include "StringUtils.hpp"
#include "TypeRegistration.hpp"

using std::cout;
using std::endl;
using std::string;
using std::vector;

static void extractObject(BinaryReader &is, const string &dir, Indent indent);

static bool detect(BinaryReader &is, const string &filename) {
    return is.readString(4)=="GLCF";
}

static void extractFile(BinaryReader &is, const string &dir, Indent indent) {
    uint32_t unknown1=is.readInt();
    if (unknown1)
        throw "unusual: f.unknown1!=0";
    
    uint32_t unknown2=is.readInt();
    if (unknown2)
        throw "unusual: f.unknown2!=0";
    
    uint32_t unknown3=is.readInt();
    if (unknown3!=1) {
        cout << indent << "f.unknown3=" << unknown3 << "\n";
        throw "unusual: f.unknown3!=1";
    }
    
    is.readInt(); // length (d19=136, d10=)
    is.readInt(); // 2
    is.readInt(); // hl
    is.readInt(); // hl
    is.readInt(); // 0
    
    uint32_t mimeTypeLength=is.readInt();
    
    is.readInt(); // type-1
    is.readInt(); // type-2
    is.readInt(); // ?-1
    is.readInt(); // ?-2
    is.readInt(); // ?-3
    is.readInt(); // ?-4
    
    uint32_t length=is.readInt();
    uint32_t unknown8=is.readInt(); // 0
    if (unknown8!=0)
        throw "unusual: f.unknown8!=0";
    is.readInt(); // ?
    
    uint32_t unknown10=is.readInt();
    if (unknown10==0x2000100)
        {}
    else if (unknown10==0x2010000)
        cout << indent << "unknown11=" << Hex<>(is.readInt()) << "\n";
    else {
        cout << indent << "unknown10=" << Hex<>(unknown10) << "\n";
        throw "unusual unknown10 value";
    }
    
    string filename=is.readUnicodeString(is.readInt());
    cout << indent << "[FILE] " << filename << endl;
    if (mimeTypeLength)
        cout << indent << "\tType: " << is.readString(mimeTypeLength) << endl;
    
    is.extract(dir+"/"+filename, 0, length, true);
}

static void extractDirectory(BinaryReader &is, const string &dir, Indent indent) {
    uint32_t unknown1=is.readInt();
    if (unknown1)
        throw "unusual: unknown1!=0";
    
    uint32_t unknown2=is.readInt();
    if (unknown2)
        throw "unusual: unknown2!=0";
    
    uint32_t count=is.readInt();
    uint32_t unknown3=is.readInt();
    uint32_t unknown4=is.readInt();
    uint32_t headerLengthA=is.readInt();
    uint32_t headerLengthB=is.readInt();
    uint32_t nDirectories=is.readInt();
    uint32_t nFiles=is.readInt();
    
    uint32_t unknown9=is.readInt();
    if (unknown9)
        throw "unusual: unknown9!=0";
    
    uint32_t headerLength=is.readInt();
    if (headerLength<28)
        throw "bad directory header length";
    
    if (unknown4!=2) {
        cout << indent << "unknown4=" << unknown4 << "\n";
        throw "unusual: unknown4!=2";
    }
    
    uint32_t unknown10=is.readInt();
    if (unknown10==0x2000100)
        {}
    else if (unknown10==0x2010000)
        cout << indent << "unknown11=" << Hex<>(is.readInt()) << "\n";
    else {
        cout << indent << "unknown10=" << Hex<>(unknown10) << "\n";
        throw "unusual unknown10 value";
    }
    
    string name=is.readUnicodeString(is.readInt());
    cout << indent << "[DIR] " << name << " (" << nDirectories << "/" <<
        nFiles << ")" << endl;
    
    string path=dir+'/'+name;
    mkdir(path.c_str(), 0770);
    for (unsigned i=0; i<count; i++)
        extractObject(is, path, indent);
}

static void extractObject(BinaryReader &is, const string &dir, Indent indent) {
    uint32_t type=is.readInt();
    if (type==0x464c4452)
        extractDirectory(is, dir, indent);
    else if (type==0x46494c45)
        extractFile(is, dir, indent);
    else
        throw "unknown type";
}

static void extract(BinaryReader &is, const string &dir) {
    (void)dir;
    
    if (is.readString(4)!="GLCF")
        throw "bad magic";
    
    is.readInt();
    is.readShort();
    is.readShort();
    is.readInt();
    
    BinaryReader header=is.window(is.readInt());
    header.readInt();
    header.readInt();
    header.readInt();
    header.readInt();
    uint32_t count=header.readInt();
    header.readInt();
    
    for (unsigned i=0; i<count; i++)
        extractObject(is, dir, Indent());
    
    if (!is.atEnd())
        cout << "Something went wrong: file was not read until the end" << endl;
}

TR(lcf);