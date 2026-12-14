#ifndef BEE_FISH_SERVER__JSON_APP_H
#define BEE_FISH_SERVER__JSON_APP_H

#include "../Miscellaneous/Miscellaneous.hpp"
#include "../json/json-parser.h"
#include "../Script/Script.hpp"
#include "../web-request/web-request.h"
#include "../query/Query.hpp"

#include "session.h"
#include "app.h"
#include "authentication.h"
#include "file-system-app.h"


namespace BeeFishHTTPS {
using namespace std;
using namespace BeeFishWeb;

    class JSONApp : public App {
    public:
        JSONApp(
            Session* session,
            ResponseHeaders& responseHeaders,
            BeeFishHTTPS::Authentication& authentication
        ) : App(session, responseHeaders, authentication)
        {
        }


        virtual void handleResponse()
        override
        {
            
            if (!authentication().authenticated())
            {
                return;
                //throw std::runtime_error("Not authenticated");
            }
            
            _responseHeaders.replace(
                "cache-control",
                BeeFishMiscellaneous::_noCacheControl
            );

            
            BString error;
    
                /*
            const BString& clientIPAddress = 
                session()->ipAddress();
                */

            const BString& method =
                request()->method();
            
            const BString& origin = _session->origin();
            const BString& host = _session->host();
                
            URL url =
                URL(
                    request()->url(),
                    host
                );
                
            if (url.path() == "/" &&
                url.search() == "")
            {
                return;
            }
            
            if (url.path() == "/x")
            {
                if (method == "POST")
                {
                    _content =
                        BString("\"") +
                        "No one can override x!" +
                        BString("\"");
                     _serve = App::SERVE_CONTENT;
                     _status = 500;
                     _statusText = "ok";
                     return;
                }
                
                // Allow filesystem app
                // to handle this
                return;
                
                
            }
            
            
            BString contentType;
            if (request()->headers().contains("content-type"))
                contentType = request()->headers()["content-type"];
            else
                contentType = "text/html; charset=utf-8";
                    
            Authentication::ScopedDatabase database(authentication());
            
            JSONPath jsonPath;
            
            try {
                jsonPath = JSONPath::fromString(
                    authentication(),
                    *database,
                    url,
                    method
                );
                
                _bookmark = jsonPath.index();
            }
            catch (JSONPath::PathNotFoundException& exception)
            {
                return;
            }
            
            
            _contentLength = -1;
            if ((method == "GET"))
            {
                if (
                    url.search().contains("index") &&
                    url.search()["index"].size())
                {
                    // Fetch by index
                    _responseHeaders.replace(
                        "content-type",
                        "application/json; charset=utf-8"
                    );
                    _serve = App::SERVE_JSON;
                }
                else if (
                    url.search().value().length()
                )
                {
                    _responseHeaders.replace(
                        "content-type",
                        "application/json; charset=utf-8"
                    );
            
                    _serve = App::SERVE_QUERY;
                    _status = 200;

                    return;
                }
                

                // Check for HTTP field
                // This is a special case for serving
                // HTTP content
                else if (jsonPath.contains("{HTTP}") &&
                    jsonPath["{HTTP}"].contains("content-type") &&
                    jsonPath["{HTTP}"]["content-type"].type() == Type::STRING)
                {
                    
    
                    BString contentType = 
                    jsonPath
                        ["{HTTP}"]
                        ["content-type"]
                        .getString();
                        
                    _responseHeaders.replace(
                        "content-type",
                        contentType
                    );
                    
                
                    if (jsonPath["{HTTP}"].contains("content-length") &&
                        jsonPath["{HTTP}"]["content-length"].type() == Type::INTEGER)
                    {
                        _contentLength =
                            jsonPath
                            ["{HTTP}"]
                            ["content-length"]
                            .getInteger();
                        
                    }
                    else
                        _contentLength = -1;
                        
                    _serve = App::SERVE_HTTP;

                }
/*
else if (
                    !url.search().value().size() &&
                    jsonPath.type() == Type::UNDEFINED &&
                    
                )
                {
                    redirect("x");
                    return;
                }
*/
                else if (url.path().length())
                {

                    _responseHeaders.replace(
                        "content-type",
                        "application/json; charset=utf-8"
                    );
                    _serve = App::SERVE_JSON;
                }
                
                _status = 200;
                return;
            }
            else if (method == "POST")
            {
                if (!url.toString().startsWith(
                       url.origin() +
                       BString("/my")
                    )
                )
                {
                    // Only /my posts allowed
                    return;
                }
                
                _responseHeaders.replace(
                    "content-type",
                    "application/json; charset=utf-8"
                );
                
                // Save the parent
                JSONPath parent = jsonPath.parent();
                

                if (contentType.startsWith("application/json"))
                {

                    // Posting JSON, remove {HTTP}
                    if (jsonPath.contains("{HTTP}"))
                        jsonPath.deleteProperty("{HTTP}");
                    
                    // Stream posted file to
                    // database
                    WebRequest postRequest(true);
                    
                    BeeFishDatabase::JSONPathParser
                        parser(
                            authentication(),
                            jsonPath,
                            postRequest,
                            clog
                        );

                    if (!parseWebRequest(parser)) {
                        _content = BString("\"") + 
                            parser.getError().escape() +
                            BString("\"");
                        _serve = App::SERVE_CONTENT;
                        _status = 500;
                        _statusText = "JSONPathParser error";
                        return;
                        
                    }
                    
                    if (jsonPath.type() == Type::UNDEFINED)
                    {
                        jsonPath = parent;
                    }
                }
                else {
        
                    JSONPath http = jsonPath["{HTTP}"];
    
                    JSONPath content = 
                        http["content"];
                    
                    WebRequest postRequest(false);
                    BeeFishParser::Parser parser(postRequest);
                    
                    Index contentLength = 0;
                    Index pageIndex = 0;
                    BString text;
                    BString partWord;
                    bool base64EncodeData =
                        contentType.startsWith("image") ||
                        contentType.startsWith("audio");
                    
                    PagedStream pagedStream(
                        [&parser, &partWord, &content, &contentType, &pageIndex](const BString& encoded)
                        {
                            if (pageIndex == 0)
                            {
                                BString header = 
                                    BString("data:") + 
                                    contentType +
                                    BString(";base64,") +
                                    encoded;
                                    
                                content.setString(
                                    header,
                                    pageIndex++, 
                                    false, 
                                    partWord);
                            }
                            else 
                            {
                                content.setString(
                                    encoded, 
                                    pageIndex++,
                                    false, 
                                    partWord
                                );
                            }
                        }
                    );
                    
                    BeeFishMisc::Base64EncodeStream
                        base64(pagedStream);
                        
                    postRequest.setOnData(
                        [&parser, &partWord, &pageIndex, &contentLength, &content, &base64EncodeData, &base64](const BString& data) {
                            contentLength += data.size();
                            if (base64EncodeData)
                            {
                                base64 << data;
                            }
                            else {
                                content.setString(data, pageIndex++, true, partWord);
                            }
                        }
                    );
                    
                    if (!parseWebRequest(parser))
                    {
                        content.endString(pageIndex, !base64EncodeData, partWord);
                        throw std::runtime_error("Invalid input post to json-app.h");
                    }

                    postRequest.flush();
                    
                    if (base64EncodeData)
                    {
                        base64.flush();
                    }
                
                    content.endString(pageIndex, !base64EncodeData, partWord);
                    http["content-type"].setString(contentType);
                    http["content-length"].setInteger(contentLength);
                    
                }
                
                _content = BString("\"") + jsonPath.toString(authentication()).escape() + BString("\"\n");
                _serve = App::SERVE_CONTENT;
                _status = 200;
                _statusText = "ok";
                return;
                    
            }
            
            
        }
        
        virtual BString name()
        {
            return "JSON app";
        }
        
    };

    

}

#endif
