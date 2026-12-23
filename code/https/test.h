#ifndef BEE_FISH__HTTPS_TEST_HPP
#define BEE_FISH__HTTPS_TEST_HPP
#include <filesystem>
#include <bits/stdc++.h>
#include "../Miscellaneous/Miscellaneous.hpp"
#include "../test/test.h"
#include "../Id/Id.hpp"

namespace BeeFishHTTPS {

    using namespace BeeFishJSON;
    using namespace BeeFishMisc;
    using namespace BeeFishDatabase;
    using namespace BeeFishScript;
    using namespace BeeFishTest;
    using namespace BeeFishId;
    
    using namespace std::filesystem;

  // inline bool testURLQuery(Path userData, const BString& uri, const BString& queryStr, bool expectedResult, const BString& expectedValue = "");
    inline bool testLogon(const BString& origin);
    inline bool testAllFiles(const BString& origin, string directory);
    inline bool testFile(const BString& origin, filesystem::path file, bool expect = true);
    inline bool testQueries(const BString& origin);
    
    inline bool test(BString origin) {
        cout << "Testing HTTPS for " << origin << endl;
        bool success = true;
    
        success = success &&
            testLogon(origin);
            
    
        success = success &&
            testAllFiles(origin, TEST_DIRECTORY);

        success = success &&
            testQueries(origin);
            
        outputSuccess(success);
        
        return success;
    }
    
    inline bool testQueries(const BString& origin)
    {
        cout << "Test Queries: ";
            
        stringstream stream;
            stream
                << "curl "
                << origin  << "/?json%20or%20sample"
                << " -c cookies -b cookies";
                
                
        string command = stream.str();
        cout << command << endl;
        bool success = (system(command.c_str()) == 0);
            
        outputSuccess(success);
        
        return success;
            
    }
    
    
    std::optional<bool> testParser(Parser* parser) {

        parser->read(cin);
 
        parser->eof();

        cout << endl;

        return parser->result();

    }
    
    inline bool testAllFiles(const BString& origin, string directory)
    {
        cout << "Testing all files in " << directory << endl;

        bool success = true;
        
        vector<filesystem::path> files;

        for (const auto & entry : directory_iterator(directory))
        {
            files.push_back(entry);
        }

        sort(files.begin(), files.end());

        // Test via apache web server
        for (auto file : files) {
            if (success)
                success = testFile(origin, file, true);
            else
                break;
        }

        outputSuccess(success);

        return success;
    }
    
    inline bool testLogon(const BString& origin)
    {
        cout << "Testing logon" << endl;

        
        stringstream stream;
        bool success = true;
        
        success = (system("rm -f cookies") == 0);
        

        BeeFishScript::Object auth {
            {"method", "logon"},
            {"secret", "boo"}
        };
        
        BString str = auth.str(false).escape();
        
        stream
            << "curl "
            << origin  << "/authenticate"
            << " -c cookies -b cookies "
            << " -d \"" << str << "\""
            << " -s -k > /dev/null";


        string command = stream.str();

        cout << "\t" << command << endl;
        
        success = (system(command.c_str()) == 0);
        
        outputSuccess(success);
        
        return success;
    }
    
    inline bool testFile(const BString& origin, filesystem::path file, bool expect)
    {
        cout << "\tTesting "
            << file.filename()
            << " ";

        string tempFile =
            TEMP_DIRECTORY;
            
        tempFile += "test.curl.txt";
        remove(tempFile);
        
        stringstream stream;
        bool success = true;

        stream << 
            "curl -X POST " <<
            origin << "/my/" <<
            file.filename() << " "
            << "-c cookies -b cookies " <<
            "-H \"Content-Type: application/json; charset=utf-8\" " <<
            "-H Expect: " <<
            "-T " << file
            << " -s -k > /dev/null";


        string command = stream.str();

        success &= (system(command.c_str()) == 0);

        if (success && expect) {
             
            stringstream stream1;
            stream1
                << "curl "
                << origin  << "/my/" << file.filename() << " "
                << "-c cookies -b cookies "
                << " -s -k > "
                << tempFile;
                
            string command = stream1.str();
            success &= (system(command.c_str()) == 0);

            // Compare the files
            success = success &&
                compareFiles(tempFile, file);

            
        }

        remove(tempFile);
        
        outputSuccess(success);
        return success;
    }
    
    
}

#endif