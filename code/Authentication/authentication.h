#ifndef BEE_FISH_AUTHENTICATION__AUTHENTICATION_H
#define BEE_FISH_AUTHENTICATION__AUTHENTICATION_H

#include <exception>
#include <ctime>

#include "../Miscellaneous/Miscellaneous.hpp"
#include "../Database/Database.hpp"
#include "server.h"


namespace BeeFishAuthentication {
using namespace BeeFishDatabase;
using namespace BeeFishPowerEncoding;
using namespace BeeFishMisc;


class Authentication
{
private:

    bool _authenticated = false;

protected:
    Server* _server;
    bool _deleteServer = false;
    BString _sessionId;
    BString _origin;
    BString _ipAddress;
    BString _userId;
    
public:
    
    
    static time_t epoch_seconds()
    {
        std::time_t result = std::time(nullptr);
        std::localtime(&result);
        return result;
    }


    

public:
    Authentication(
        Server* server,
        BString origin,
        BString ipAddress,
        BString sessionId = ""
    ) :
        _server(server),
        _sessionId(sessionId),
        _origin(origin),
        _ipAddress(ipAddress)
        
    {
        _authenticated = false;

        if (_sessionId.size())
            authenticate();
    }
    
    Authentication(
        BString origin,
        BString databaseFilename = DATABASE_FILENAME,
        BString sessionId = "",
        BString ipAddress = "127.0.0.1"
        
    ) :
        _server(
            new BeeFishAuthentication::Server(
                origin,
                databaseFilename
            )
        ),
        _deleteServer(true),
        _sessionId(sessionId),
        _origin(origin),
        _ipAddress(ipAddress)
    {
        _authenticated = false;

        if (_sessionId.size())
            authenticate();
    }
    
    virtual ~Authentication()
    {
        if (_deleteServer)
            delete _server;
    }

public:
    
    
    virtual void logon(const BString& secret)
    {

        if (!_ipAddress.size())
            throw runtime_error("Missing ip-address");

        if (!secret.size())
            throw runtime_error("Missing secret");

        _authenticated = false;

        // Save the secret
        BString hashSecret =
            secret.sha3();

        ScopedDatabase database(*this);
        
        Path rootPath = database->authentication();

        Path secrets = rootPath
                       [SECRETS]
                       [hashSecret];
                       
        Path::ScopedLock
            lock(secrets);
            
        // Get or set the userId
        if (secrets.hasData())
            _userId = secrets.getStringData();
        else
        {
            _userId =
                BString::createRandom(
                    USER_ID_SIZE
                );

            secrets.setData(_userId);

        }

        // Set the user data path
        Path userData = database->userData(_userId);

        // Create the session id
        // (Note, we use toHex, not toBase64 due to
        // cookie encoding rules)
        _sessionId =
            BString::createRandom(
                SESSION_ID_SIZE
            );

        // get the session data
        Path sessionData =
            database->sessionData(_ipAddress, _sessionId);


        // Save the user id
        sessionData[USER_ID]
        .setData(_userId);


        // Save last authenticated
        time_t lastAuthentication = epoch_seconds();

        sessionData[LAST_AUTHENTICATION]
        .setData<time_t>(lastAuthentication);

        _authenticated = true;


    }

    virtual void logoff()
    {
        if (_authenticated)
        {
            ScopedDatabase database(*this);

            Path sessionData =
                database->sessionData(
                    _ipAddress,
                    _sessionId
                );

            sessionData.clear();
        }

        _sessionId.clear();
        _userId.clear();

        _authenticated = false;

    }

    virtual bool authenticate() {

        _authenticated = false;
        
        ScopedDatabase database(*this);

        if ( _ipAddress.size() &&
                _sessionId.size() )
        {

            Path sessionData =
                database->sessionData(
                    _ipAddress,
                    _sessionId
                );
                
            Path::ScopedLock
                lock(sessionData);

            if ( sessionData
                    [LAST_AUTHENTICATION]
                    .hasData() )
            {

                time_t lastTime =
                    sessionData
                    [LAST_AUTHENTICATION]
                    .getData<time_t>();

                // 1 hour duration
                if ( (epoch_seconds() - lastTime)
                        < LOGON_TIMEOUT )
                {
                    _authenticated = true;

                    sessionData
                    [LAST_AUTHENTICATION]
                    .setData<time_t>(epoch_seconds());

                    _userId =
                        sessionData[USER_ID]
                        .getStringData();

                    // Set the user data path
                    Path userData =
                        database->userData(_userId);

                }
            }
        }

        return _authenticated;

    }

public:

    Server* server() const
    {
        return _server;
    }
    
    virtual void write(BeeFishScript::Object& object) const {
        object["authenticated"] = _authenticated;
        if (_authenticated)
        {
            object["timeout"] =
                BeeFishScript::Integer(LOGON_TIMEOUT);
            object["sessionId"] = sessionId();
            object["userId"] = userId();
        }
        else
            object["timeout"] =
                BeeFishScript::Integer(0);
    }

    operator bool() const
    {
        return _authenticated;
    }

    bool authenticated() const
    {
        return _authenticated;
    }

    const BString& sessionId() const
    {
        return _sessionId;
    }

    BString& sessionId()
    {
        return _sessionId;
    }

    const BString& userId() const
    {
        return _userId;
    }
    
    const BString& origin() const
    {
        return _origin;
    }
    
    class ScopedDatabase
    {
    private:
        Authentication& _authentication;
        JSONDatabase* _database;
    public:
        ScopedDatabase(Authentication& authentication) :
            _authentication(authentication)
        {
            _database =
                _authentication.server()->requestDatabase();
        }
        
        ~ScopedDatabase()
        {
            _authentication.server()->releaseDatabase(_database);
        }

        JSONDatabase* operator -> () {
            return _database;
        }
        
        JSONDatabase& operator * () {
            return *_database;
        }
    };

};



};

#endif