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

static size_t findExtractMidi(BinaryReader &is, const string &outDir) {
    ByteArray data=is.readAll();
    size_t count=0;
    
    for (size_t offset=0; offset<data.size(); offset++) {
        StreamReader reader(data, offset);
        if (detectMidi(reader, offset)) {
            size_t length=reader.getOffset()-offset;
            cout << "[MIDI] found at " << offset << ", " << length << " bytes" << endl;
            
            char buffer[32];
            snprintf(buffer, sizeof(buffer), "0x%06zX", offset);
            
            string filename=outDir+'/'+buffer+".midi";
            File outFile(filename.c_str(), O_WRONLY|O_TRUNC|O_CREAT);
            outFile.write(&data[offset], length);
            
            count++;
        }
    }
    
    return count;
}

size_t findExtract(BinaryReader &is, const string &format, const string &outDir) {
    if (format=="midi")
        return findExtractMidi(is, outDir);
    else
        return string::npos;
}
