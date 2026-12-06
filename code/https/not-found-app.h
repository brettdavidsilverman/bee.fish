#ifndef BEE_FISH_SERVER__NOT_FOUND_APP_H
#define BEE_FISH_SERVER__NOT_FOUND_APP_H

#include "../Miscellaneous/Miscellaneous.hpp"
#include "../json/json-parser.h"
#include "../Script/Script.hpp"
#include "../web-request/web-request.h"
#include "session.h"
#include "app.h"
#include "authentication.h"


namespace BeeFishHTTPS {
using namespace std;
using namespace BeeFishWeb;

    class NotFoundApp : public App {
    public:
        NotFoundApp(
            Session* session,
            ResponseHeaders& responseHeaders,
            BeeFishHTTPS::Authentication& authentication
        ) : App(session, responseHeaders, authentication)
        {
        }


        virtual void handleResponse()
        override
        {

            //URL& url = request()->url();
            const BString& method = request()->method();
            
            _responseHeaders.replace(
                "content-type",
                "application/json; charset=utf-8"
            );
            
            if (method == "GET")
            {
            /*
                _content = "\"" +
                    session()->host() +
                    request()->url().toString().escape() +
                    " Not found" +
                    "\"";
                */
                _statusText = "Not found";
            }
            else if (method == "POST")
            {
                /*
                _content = "\"" +
                    session()->host() +
                    request()->url().toString().escape() +
                    " Not writable" +
                    "\"";
                */
                _statusText = "Not writable";
            }
                
            _content = "\"" + _statusText + "\"";
            _serve = App::SERVE_CONTENT;
            
            _status = 404;
        }
        
        virtual BString name()
        {
            return "Not found app";
        }

        
    };

    

}

#endif
