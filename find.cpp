/*******************************************************************************
 *  Find and extract files of different formats from firmwares
 *  
 *  © 2024-2026, Sauron <fpsxdump@saur0n.science>
 ******************************************************************************/

#include <iostream>
#include "REUtils.hpp"

using std::cout;
using std::endl;
using std::string;
using upp::File;

class StreamReader {
public:
    StreamReader(const ByteArray &ba, size_t offset) :
        ba(ba), offset(offset) {}
    uint8_t getByte() {
        if (offset>=ba.size())
            throw false;
        else
            return ba[offset++];
    }
    uint16_t getShort() {
        if (offset+1>=ba.size())
            throw false;
        else {
            uint16_t result=(ba[offset]<<8)|ba[offset+1];
            offset+=2;
            return result;
        }
    }
    uint32_t getInteger() {
        if (offset+1>=ba.size())
            throw false;
        else {
            uint32_t result=(ba[offset]<<24)|(ba[offset+1]<<16)|(ba[offset+2]<<8)|ba[offset+3];
            offset+=4;
            return result;
        }
    }
    void match(const std::initializer_list<char> &chars) {
        if (offset+chars.size()>=ba.size())
            throw false;
        for (auto i=chars.begin(); i!=chars.end(); ++i)
            if (*i!=ba[offset++])
                throw false;
    }
    void matchShort(uint16_t value) {
        if (getShort()!=value)
            throw false;
    }
    void matchInteger(uint32_t value) {
        if (getInteger()!=value)
            throw false;
    }
    void skip(uint16_t length) {
        if (offset+length>ba.size())
            throw false;
        else
            offset+=length;
    }
    size_t getOffset() const { return offset; }
    
private:
    const ByteArray &ba;
    size_t offset;
};

static bool detectJpeg(StreamReader &reader, size_t offset) {
    try {
        bool result=false;
        
        if (reader.getByte()!=0xFF)
            return false;
        if (reader.getByte()!=0xD8)
            return false;
        
        enum { START, MARKER, SCAN } state=START;
        for (bool end=false; !end;) {
            uint8_t byte=reader.getByte();
            
            if (state==START) {
                if (byte!=0xFF)
                    end=true;
                else
                    state=MARKER;
            }
            else if (state==MARKER) {
                uint16_t length;
                
                switch (byte) {
                case 0xC0:
                case 0xC4:
                case 0xDB:
                case 0xE0:
                case 0xE1:
                case 0xE2:
                case 0xE3:
                case 0xE4:
                case 0xE5:
                case 0xE6:
                case 0xE7:
                case 0xE8:
                case 0xE9:
                case 0xEA:
                case 0xEB:
                case 0xEC:
                case 0xED:
                case 0xEE:
                case 0xEF:
                    length=reader.getShort();
                    if (length<2)
                        end=true;
                    else
                        reader.skip(length-2);
                    state=START;
                    break;
                case 0xD0:
                case 0xD1:
                case 0xD2:
                case 0xD3:
                case 0xD4:
                case 0xD5:
                case 0xD6:
                case 0xD7:
                    state=START;
                    break;
                case 0x00:
                case 0xDA:
                    state=SCAN;
                    break;
                case 0xD9:
                    end=true;
                    result=true;
                    break;
                case 0xDD:
                    reader.skip(4);
                    state=START;
                    break;
                default:
                    cout << "[JPEG] unknown chunk " << std::hex << unsigned(byte) << endl;
                    end=true;
                }
            }
            else if (state==SCAN) {
                if (byte==0xFF)
                    state=MARKER;
            }
        }
        
        return result;
    }
    catch (bool) {
        return false;
    }
}

static bool detectMidi(StreamReader &reader, size_t offset) {
    try {
        reader.match({'M', 'T', 'h', 'd'});
        reader.matchInteger(6); // FIXME: header length
        reader.matchShort(0); // FIXME: format version
        uint16_t blocks=reader.getShort();
        reader.getShort();
        for (uint16_t i=0; i<blocks; i++) {
            reader.match({'M', 'T', 'r', 'k'});
            uint32_t blockLength=reader.getInteger();
            reader.skip(blockLength);
        }
        return true;
    }
    catch (bool) {
        return false;
    }
}

static size_t findExtract(bool (*detect)(StreamReader &reader, size_t offset), const char * extension, BinaryReader &is, const string &outDir) {
    ByteArray data=is.readAll();
    size_t count=0;
    
    for (size_t offset=0; offset<data.size(); offset++) {
        StreamReader reader(data, offset);
        if (detect(reader, offset)) {
            size_t length=reader.getOffset()-offset;
            cout << "[" << extension << "] found at " << offset << ", " << length << " bytes" << endl;
            
            char buffer[32];
            snprintf(buffer, sizeof(buffer), "0x%06zX", offset);
            
            string filename=outDir+'/'+buffer+'.'+extension;
            File outFile(filename.c_str(), O_WRONLY|O_TRUNC|O_CREAT);
            outFile.write(&data[offset], length);
            
            count++;
        }
    }
    
    return count;
}

size_t findExtract(BinaryReader &is, const string &format, const string &outDir) {
    if (format=="jpeg")
        return findExtract(detectJpeg, "jpeg", is, outDir);
    else if (format=="midi")
        return findExtract(detectMidi, "midi", is, outDir);
    else
        return string::npos;
}
