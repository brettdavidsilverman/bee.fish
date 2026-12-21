#ifndef BEE_FISH_DATABASE_JSON_PATH_HPP
#define BEE_FISH_DATABASE_JSON_PATH_HPP
#include "../Id/Id.hpp"
#include "../json/json.h"
#include "../json/json-parser.h"
#include "../Database/DatabaseBase.hpp"
#include "../Database/Path.hpp"
#include "../web-request/web-request.h"
#include "../Authentication/authentication.h"

#include "NullStream.hpp"
#include "JSONIndex.hpp"

namespace BeeFishDatabase {

using namespace BeeFishPowerEncoding;
using namespace BeeFishParser;
using namespace BeeFishScript;
using namespace BeeFishJSON;
using namespace BeeFishAuthentication;


class JSONPath :
    public Path
{
public:
    inline static const Index VALUE = 0;
    inline static const Index PROPERTIES = 1;
    inline static const Index POSITIONS = 2;
    inline static const Index CASCADE = 3;
    inline static const Index ID = 4;
    inline static const Index INDEXED = 5;
    inline static const Index CHILDREN = 6;
    
    class Sort {
    public:
        enum _Sort{
            Key = 0,
            Id = 1
        } _value;
        
        Sort(_Sort value = Key) :
            _value(value)
        {
        }
        
        Stack getStack(const JSONPath& json) const
        {
            Stack stack;
              
            switch (_value)
            {
            case _Sort::Id:
            {
                
                BeeFishDatabase::Id id = json.id();
                stack << id;

                break;
            }
            case _Sort::Key:
            {
                BeeFishDatabase::Key key = json.toKey();
                
                stack << key;
                break;
            }
            };
            
            return stack;
            
        }
        
        friend PowerEncoding& operator >>
        (
            PowerEncoding& input,
            Sort& sort
        )
        {
            input >> sort._value;
            
            return input;
        }
        
        friend PowerEncoding& operator <<
        (
            PowerEncoding& output,
            const Sort& sort
        )
        {
            output << sort._value;
            
            return output;
        }
        
        friend PowerEncoding& operator >>
        (
            PowerEncoding& input,
            Sort::_Sort& sort
        )
        {
            Index value;
            
            input >> value;
            
            sort =
                (Sort::_Sort)value;
            
            return input;
        }
        
        friend PowerEncoding& operator <<
        (
            PowerEncoding& output,
            const Sort::_Sort& sort
        )
        {
            output << (Index)sort;
            
            return output;
        }
        
    };
    
    friend ostream& operator << (ostream& output, const Sort& sort)
    {
        switch (sort._value)
        {
        case JSONPath::Sort::Id:
            output << "Id";
            break;
        case JSONPath::Sort::Key:
            output << "Key";
            break;
        };
        
        return output;
    }
    
    
public:


    using Path::contains;
    using Path::clear;
    using Path::write;

    Path::ScopedLock* _lock = nullptr;
    
    JSONPath()
    {
    }

    JSONPath(JSONDatabase& database, Index index) :
        Path(database, index)
    {

    }

    JSONPath(JSONDatabase& database, BeeFishDatabase::Id id) :
        Path(
            database,
            JSONPath::getIndexFromId(
                database,
                id
            )
        )
    {

    }
    
    JSONPath(JSONDatabase& database, const Path& start) :
        Path(database, start.index())
    {

    }

    JSONPath(Path start) :
        JSONPath((JSONDatabase&)start.database(), start)
    {
    }

    JSONPath(const JSONPath& source) :
        Path(source)
    {

    }
    
    static Index getIndexFromId(JSONDatabase& database, BeeFishDatabase::Id id)
    {
        Index index;
        database
        .ids()[id]
        .getData(index);
        
        return index;
    }
    
    static Index getIndexFromKey(Key& stack)
    {
        stack.readBit();
        
        Index count = 0;
        
        bool next;
        stack >> next;
        
        while (next)
        {
            ++count;
            
            Index order;
            stack >> order;

            Type type;
            stack >> type;
        
            if (count == 1)
            {
                BString value;
                stack >> value;
            }
            else if (type == Type::INTEGER)
            {
                Index index;
                stack >> index;
            }
            else if (type == Type::STRING)
            {
                BString value;
                stack >> value;
            }
            
            stack >> next;
    
        }
        
        Index index;
        
        stack >> index;
        
        stack.readBit();
        
        assert(stack.count() == 0);
        
        
        return index;
        
    }
    
    virtual PathBase* copy() const
    override
    {
        return new JSONPath(*this);
    }

    JSONDatabase& database() const
    {
        return (JSONDatabase&)
               Path::database();
    }


    Id id() const
    {
        if (!hasId())
            setId();
            
        Path path = *this;
        path = path[ID];
        Id id;
        path.getData<Id>(id);
        
        return id;
    }
    
    Id setId() const
    {
        Id id;
        
        return setId(id);
    }


    Id& setId(Id& id) const
    {

        database()
        .ids()[id]
        .setData(
            index()
        );
        
        Path path = *this;
        path = path[ID];
        path.setData<Id>(id);
        
        return id;
    }


    bool hasId() const
    {
        return 
            Path(*this)[ID]
            .hasData();
    }


    Path properties()
    {
        return database().properties();
    }

    Path words()
    {
        return database().words();
    }


    JSONPath operator [] (const BString& property)
    {

        setType(Type::OBJECT);

        // This creates the child and
        // indexes its properties
        Index position =
            getObjectPropertyPosition(property);


        JSONPath json = getChildren()[position];

        return json;

    }

    JSONPath operator [] (const Index& index)
    {

        if (index < 1)
        {
            throw runtime_error("Index out of bounds");
        }

        Path children = getChildren();
        Index count = 0;

        if (type() == Type::UNDEFINED)
        {
            setType(Type::ARRAY);
        }

        if (children.hasData())
            count = children.getData<Index>();

        if (index > count)
        {
            Path::ScopedLock lock(*this);

            if (children.hasData())
                count = children.getData<Index>();

            if (index > count)
            {
                if (type() == Type::ARRAY)
                {
                    while (index > count)
                    {
                        JSONPath child = children[++count];

                        child.id();

                        child.indexProperties();
                    }
                }
                else
                    throw runtime_error("Index out of bounds");

                children.setData<Index>(count);
            }
        }

        JSONPath json = getChildren()[index];


        return json;
    }

    void indexProperties()
    {
        Path path = *this;
        path = path[CASCADE];


        if (!path.hasData())
        {
            Path::ScopedLock lock(*this);
            if (!path.hasData())
            {
               // path.setData(true);
                JSONPath json = *this;
            
            
                
                while (!json.isUserRoot())
                {
                    BString property;
                    Type keyType;
                    json = json.parent(property, keyType);

                    if (keyType == Type::STRING) {
                        BString partWord;
                        addWords(property, partWord, true, true, false);
                    }

                }
                
                path.setData(true);
            }
        }


    }

protected:

    void addObject()
    {

        Id id = JSONPath::id();
        Key key = JSONPath::toKey();
        
        Path objects =
            database().objects();
            
        // Add this child to all parents
        JSONPath json = *this;
        while (!json.isRoot() &&
               !json.parent().isRoot())
        {
            objects
                [json.index()]
                [JSONPath::Sort::Id]
                [id];
            
            objects
                [json.index()]
                [JSONPath::Sort::Key]
                [key];
                
            json = json.parent();
        }

    }

    void removeObject()
    {

        Id id = JSONPath::id();
        Key key = JSONPath::toKey();
        
        database().ids().clear(id);
        
        Path objects =
            database().objects();

        JSONPath json = *this;

        // Remove this child from its parents
        while (!json.isRoot() &&
               !json.parent().isRoot())
        {
            objects
                [json.index()]
                [JSONPath::Sort::Id]
                .clear(id);
            objects
                [json.index()]
                [JSONPath::Sort::Key]
                .clear(key);
                 
            json = json.parent();
        }

        // Remove this child
        objects.clear(index());
    }

    void setType(Type type)
    {

        Path::ScopedLock lock(*this);

        if (!hasData())
        {
            setData<Type>(type);

            id();
            
            addObject();

        }
        else if (JSONPath::type() != type)
        {

            Id id = JSONPath::id();

            clear();
            setData<Type>(type);

            setId(id);

            addObject();
        }

    }


public:


    void setUndefined()
    {
        Path::ScopedLock lock(*this);

        if (type() == Type::UNDEFINED) {
            return;
        }

        if (!isRoot())
        {
            BString property;
            JSONPath parent =
                JSONPath::parent(property);
            if (parent.type() == Type::OBJECT)
            {
                parent.deleteProperty(property);
            }
            else if (parent.type() == Type::ARRAY)
                setType(Type::NULL_);
            else
                setType(Type::UNDEFINED);
        }

    }

    void setNull()
    {
        Path::ScopedLock lock(*this);
        setType(Type::NULL_);
    }


    void setBoolean(const BString& value)
    {
        Path::ScopedLock lock(*this);
        Path path = *this;
        setType(Type::BOOLEAN);
        path[VALUE].setData<BString>(value);
    }

    void setInteger(const BString& value)
    {
        Path::ScopedLock lock(*this);
        Path path = *this;
        setType(Type::INTEGER);
        path[VALUE].setData<BString>(value);
    }

    void setInteger(const Index& value)
    {
        setInteger(std::to_string(value));
    }

    void setNumber(const BString& value)
    {
        Path::ScopedLock lock(*this);
        Path path = *this;
        setType(Type::NUMBER);
        path[VALUE].setData<BString>(value);
    }

    Index getInteger()
    {
        Path path = *this;
        stringstream stream;
        stream << path[VALUE].getStringData();
        Index number;
        stream >> number;
        return number;
    }
    
    BString getString()
    {
        Path path = *this;
        Iterable iterable(path[VALUE]);
        BString value;
        
        for (auto stack : iterable)
        {
            Index index;
            stack >> index;
            value += 
                path
                [VALUE]
                [index]
                .getStringData();
        }
        
        return value;
    }

    void setString(const BString& value, Index pageIndex = 0, bool index = true)
    {

        BString partWord;
        setString(
            value,
            pageIndex,
            index,
            partWord
        );

        endString(1, true, partWord);

    }

    void setString(
        const BString& value,
        Index pageIndex,
        bool indexData,
        BString& partWord
    )
    {

        if (!_lock)
            _lock = new Path::ScopedLock(*this);

        //Path::ScopedLock lock(*this);
        
        Path path = *this;
        
        if (pageIndex == 0) {
            setType(Type::STRING);
        }
        else {
            assert(hasData());
            assert(type() == Type::STRING);
        }
        
        bool partChanged = false;
        Index max = 0;
        if (!path[VALUE].isDeadEnd())
            max = path[VALUE].max<Index>();

        BString current;
        if (pageIndex <= max &&
                !path[VALUE].isDeadEnd())
        {

            if ((current = path[VALUE][pageIndex].getStringData())
                    != value)
            {
                if (path[VALUE].hasData() &&
                        path[VALUE].getData<bool>())
                {

                    BString partRemoveWord = partWord;

                    for (Index i = pageIndex;
                            i <= max;
                            ++i)
                    {
                        BString current =
                            path[VALUE][i].getStringData();
                        removeWords(current, partRemoveWord, false, i == max);
                        path[VALUE].clear(i);
                    }

                }
                partChanged = true;
            }

        }
        else 
        {

            partChanged = true;
        }

        path[VALUE][pageIndex].setData<BString>(value);

        if (indexData && partChanged) 
        {
            addWords(value, partWord, false, false, true);
        }


    }

    void endString(
        Index pageCount,
        bool indexData,
        BString& partWord
    )
    {
        setType(Type::STRING);
        Path path = *this;
        
        addWords("", partWord, false, true, true);

        path = path[VALUE];
        Index max = 0;

        if (!path.isDeadEnd())
            max = path.max<Index>();

        bool currentIndexData =
            path.hasData() &&
            path.getData<bool>();


        for (Index i = pageCount;
                i <= max;
                ++i)
        {
            if (currentIndexData)
            {
                BString current =
                    path[i].getStringData();
                removeWords(current, partWord, false, i == max);
            }
            path.clear(i);
        }

        path.setData<bool>(indexData);

        partWord = "";
        
        Path::ScopedLock* temp =
            _lock;
        _lock = nullptr;
        delete temp;
         
    }

public:

    BString getString() const
    {
        Path path = *this;
        if (path[VALUE].isDeadEnd())
            return "";
        return path[VALUE][0].getStringData();
    }

    BString getValue() const
    {
        Path path = *this;
        if (path[VALUE].hasData())
            return path[VALUE].getStringData();
        return "";
    }

    void setObject()
    {
        Path::ScopedLock lock(*this);

        setType(Type::OBJECT);

    };

    void setArray()
    {
        Path::ScopedLock lock(*this);
        setType(Type::ARRAY);

    }

    void truncateArray(Index size)
    {

        Path children = getChildren();
        if (!children.isDeadEnd())
        {
            Index max = children.max<Index>();
            for (Index i = size + 1; i <= max; ++i)
            {
                JSONPath child = children[i];
                child.clear();
                children.clear(i);
            }
        }
        children.setData<Index>(size);


    }

    JSONPath parent() const {
        BString key;
        Type type;
        return parent(key, type, false);
    }

    JSONPath parent(BString& key, bool fetchKey = true) const
    {
        Type type;
        return parent(key, type, fetchKey);
    }

    JSONPath parent(BString& key, Type& keyType, bool fetchKey = true) const {
        Path path = *this;

        Index position = -1;


        path = path.parent(position);


        Index seperator;

        path = path.parent(seperator);

        Type type =
            path.getData<Type>();

        if (fetchKey)
        {
            if (type == Type::ARRAY)
            {
                key = std::to_string(position);
                keyType = Type::INTEGER;
            }
            else if (type == Type::OBJECT)
            {
                JSONPath object = path;
                key = object.getObjectProperty(position);
                keyType = Type::STRING;
            }

        }

        return path;
    }

    bool isUserRoot()
    {
        BString userId;
        return isUserRoot(userId);
    }
    
    bool isUserRoot(BString& userId)
    {
                
                
        if (isRoot() ||
            parent().isRoot())
        {
            return true;
        }
        
        if (!isRoot() &&
            !parent().isRoot() &&
            parent().parent().isRoot())
        {
            Type type = Type::STRING;
            parent(userId, type);
            return true;
        }
        
        return false;

    }



    BString toString(Authentication& auth) {
        JSONPath path = *this;
        BString string;
        BString key;
        const BString& userId = auth.userId();
        bool trailingSlash = false;
        Index count = 0;

        while (!path.isRoot())
        {
            ++count;
            Type keyType = Type::STRING;
            path = path.parent(key, keyType);

            if (!path.isRoot() &&
                path.parent().isRoot())
            {
                if (key == "public")
                    continue;
                    
                if (key == userId)
                {
                    key = "my";
                }
                else if ( database()
                          .users()
                          .contains(key) )
                {
                    return "";
                }

            }


            if (key != "my" && !path.isRoot()) {
                if (keyType == Type::STRING &&
                        key.isDigitsOnly())
                {
                    key = BString("\"") + key + BString("\"");
                }

            }
            
            if (!key.size() && count == 1)
                trailingSlash = true;
                
            string =
                key +
                BString("/") +
                string;

        }

        if (string.size() && !trailingSlash)
            string.pop_back();

        const BString http =
            BString("{HTTP}").encodeURI();

        if (string.contains(http))
        {
            string = string.substr(
                         0,
                         string.find(http) - 1
                     );
        }


        return string;
    }
    
public:
    

    Key toKey() const {
        
        JSONPath path = *this;
        BString string;
        
        Stack stack;
    
        BString userId;
        Type type = Type::STRING;
    
        while (!path.isUserRoot(userId))
        {
            Stack child;
            
            // next
            child << true;
            
            // place holder for
            // root/public/my
            child << 0;

            
            BString key;
        
            path = path.parent(key, type);

            child << type;
            

            if (type == Type::INTEGER)
            {
                child << std::stol(key);
            }
            else {
                
                if (key.isDigitsOnly())
                {
                    key = BString("\"") + key + BString("\"");
                }
                else {
                    key = key.toLower();
                    if (key == "{http}")
                        return path.parent().toKey();
                }
                
                child << key;
                
            }
            
            
            child.append(stack);
            
            stack = child;
            
        }

        if (!path.isRoot())
        {
            
            Stack child;
            child << true;
            
            if (path.parent().isRoot())
                child << 1;
            else {
                if (userId == "public")
                    child << 2;
                else // private
                    child << 1;
            }

            child << Type::STRING;
            
            child << userId;
            child.append(stack);
        
            stack = child;

            
        }
        
        stack << false;
        
        stack << index();
        
        assert(stack.count() == 0);
        
        // Prefix stack with 1;
        Stack temp;
        
        temp.writeBit(1);
        temp.append(stack);
        temp.writeBit(0);
        temp.reset();
        
        return temp;
    }
    

public:
    
    static BString keyToString(
        Authentication& auth,
        Stack& stack,
        Index& index
    )
    {
        stack.reset();
        
        stack.readBit();
        
        BString string;
        
        Index count = 0;
        
        bool next;
        stack >> next;
        
        while (next)
        {
            ++count;
            
            Index order;
            stack >> order;

            Type type;
            stack >> type;
        
            if (count == 1)
            {
                BString value;
                stack >> value;

                if (value == "public")
                {
                    stack >> next;
                    continue;
                }
                else if (value == auth.userId())
                    string += "my";
                else
                {
                    stack >> next;
                    break;
                   // string += value;
                }
            }
            else if (type == Type::INTEGER)
            {
                Index index;
                stack >> index;
                string += to_string(index);
            }
            else if (type == Type::STRING)
            {
                BString value;
                stack >> value;
                string += value;
            }
            
            string += "/";
            
            stack >> next;
    
        }
        
        stack >> index;
        
        stack.readBit();
        
        assert(stack.count() == 0);
        
        BString slash = "";
        
        if (string.size())
            string = string.substr(0, string.size() - 1);
            
        if (string.size())
            slash = "/";
            
        string = 
            auth.origin() +
            slash +
            string +
            BString("?index=") +
            BString(to_string(index));
        
        return string;
        
    }
    
    static BString keyToString(
        Authentication& auth,
        Id& id,
        Index& index
    )
    {
        
        Authentication::ScopedDatabase database(auth);
        index = JSONPath::getIndexFromId(
            *database,
            id
        );
        
        JSONPath path(*database, index);
        return path.toString(auth);
    }

    class PathNotFoundException : public std::runtime_error
    {
        const BString _url;

    public:
        // Pass the message to the base class constructor
        PathNotFoundException(const BString& url)
            : std::runtime_error(url),
              _url(url)
        {
        }

        const BString& url() {
            return _url;
        }
    };


    static JSONPath fromString(
        Authentication& auth,
        JSONDatabase& database,
        BeeFishWeb::URL url,
        const BString& method = "GET"
    )
    {
        const BString& origin =
            url.origin().size() ?
                url.origin() :
                auth.origin();

        if (url.search().contains("index") &&
            url.search()["index"].size())
        {
            Index index;
            try {
                index = stol(url.search()["index"]);
            }
            catch (...)
            {
                throw PathNotFoundException(url);
            }
            JSONPath path(database, index);
            URL compareURL(path.toString(auth));

            if (compareURL.path().toLower() ==
                url.path().toLower())
            {
                return path;
            }
            throw PathNotFoundException(url);
        }
        
        JSONPath originPath =
            database.json()
            [
                url.origin()
            ];

        std::vector<BString> paths =
            url.paths();

        // Loop through all tokens
        JSONPath path = originPath;
        bool success = true;
        bool first = true;

        const BString& userId = auth.userId();

        for (BString key : paths)
        {
            key = key.decodeURI();

            if (first)
            {
                first = false;
                if (key == "my")
                {
                    path = path[userId];
    
    
                    continue;
                }
                else if (key == userId)
                {
                    path = path[userId];
                    continue;
                }
                else if (database
                         .users()
                         .contains(key))
                {
                    success = false;
                    break;
                }
                else
                {
                    path = path["public"];
                }
                
                first = false;
                    
            }
        

            if (key.isDigitsOnly()) {
                Index index = atol(key.c_str());
                if (path.contains(index))
                    path = path[index];
                else {
                    success = false;
                    break;
                }
            }
            else {
                if (key.startsWith("\"") &&
                        key.endsWith("\"") &&
                        key.length() > 1
                   )
                {
                    key =
                        key.substr(
                            1,
                            key.length() - 2
                        );
                }

                if (path.contains(key) || method == "POST")
                    path = path[key];
                else {
                    success = false;
                    break;
                }

            }

            first = false;

        }

        if (!success) {
            throw PathNotFoundException(url);
        }

        if (first)
        {
            path = path["public"];
        }
        
        return path;
    }

    bool contains(const BString& property)
    {
        if (type() != Type::OBJECT)
            return false;

        Path path =
            properties();

        if (!path.contains(property))
        {
            return false;
        }

        path = path[property];


        bool contains =
            getObjectProperties()
            .contains(path);

        return contains;

    }

    bool contains(const char* property)
    {
        return contains(BString(property));
    }

    bool contains(const Index& index)
    {
        if ((type() != Type::ARRAY) &&
                (type() != Type::OBJECT))
            return false;

        Path children = getChildren();

        if (!children.contains(index))
        {
            return false;
        }


        return true;

    }

    Index getObjectPropertyPosition(const BString& property)
    {


        // Get the property index
        Path propertyPath =
            properties()[property];

        // Get the position
        Index position;

        Path objectPropertyPath =
            getObjectProperties()[propertyPath];

        if (!objectPropertyPath.hasData())
        {
            Path::ScopedLock lock(*this);
            if (!objectPropertyPath.hasData())
            {
                // New property
                // Update the properties counter
                propertyPath[index()];

                // Update positions
                position = ++getChildren();

                getPositions()[position].setData<Index>(propertyPath.index());
                objectPropertyPath.setData<Index>(position);

                JSONPath childPath = getChildren()[position];
                childPath.setId();
                childPath.indexProperties();

            }
        }



        position = objectPropertyPath.getData<Index>();


        return position;
    }


    BString getObjectProperty(Index position)
    {

        Path path = getPositions();

        path = path[position];

        Index index = path.getData<Index>();

        BString property;
        Path propertyPath(database(), index);
        propertyPath.parent(property);

        return property;

    }

    JSONPath operator [] (const char* key)
    {
        return (*this)[BString(key)];
    }
    
    BString tabs(Index tabCount) const
    {
        return string(tabCount * TAB_SPACES, ' ');
    }


    Path getChildren()
    {

        Path path = *this;

        path << CHILDREN;

        return path;
    }

    Path getPositions()
    {

        Path path = *this;

        path << POSITIONS;

        return path;
    }

    Path getObjectProperties()
    {
        Path path = *this;
        path << PROPERTIES;
        return path;
    }

    Index getPropertyCount()
    {
        Path path = *this;

        if (type() != Type::OBJECT)
            return 0;

        Path children = getChildren();

        if (children.hasData())
        {
            Index count =
                children.getData<Index>();
            return count;
        }

        return 0;
    }

    Type type() const {
        Path path(*this);

        if (!path.hasData())
            return Type::UNDEFINED;

        return path.getData<Type>();
    }

public:
    void clear()
    {
        switch (type())
        {
        case Type::STRING:
        {
            removeWords();
            
            Path path = *this;
            path.clear(VALUE);
        }
        case Type::UNDEFINED:
        case Type::NULL_:
        case Type::BOOLEAN:
        case Type::INTEGER:
        case Type::NUMBER:
        case Type::USER:
            break;
        case Type::ARRAY:
        {

            Path children = getChildren();
            Iterable iterable(children);
            Path clearChildren = getChildren();
            for (auto stack : iterable)
            {
                Index index;
                stack >> index;
                JSONPath item = (*this)[index];
                item.clear();
                clearChildren.clear(index);
            }

            break;
        }
        case Type::OBJECT:
        {
            Path children = getChildren();
            Iterable iterable(children);

            for (auto stack : iterable)
            {
                Index index;
                stack >> index;
                BString property = getObjectProperty(index);
                deleteProperty(property);
            }

            break;

        }
        }


        removeObject();

        Path::clear();

    }

public:
    void deleteProperty(const BString& property)
    {

        if (!contains(property))
            return;

        JSONPath json = (*this)[property];

        // Remove parent properties
        JSONPath path = json;

        while (!path.isUserRoot())
        {
            BString property;
            Type keyType;
            path = path.parent(property, keyType);

            if (keyType == Type::STRING)
                json.removeWords(property, true);

        }


        Index position = getObjectPropertyPosition(property);
        Path propertyPath = properties()[property];

        json.clear();

        if (propertyPath.contains(index()))
        {
            propertyPath.clear(index());
            if (propertyPath.isDeadEnd())
                properties().clear(property);
        }


        getObjectProperties().clear(propertyPath);
        getChildren().clear(position);
    
    }
    
    

private:
    void addWords(const BString& word, bool isWholeWord = true)
    {
        BString partWord = "";
        addWords(word, partWord, isWholeWord, true, true);
    }

    void addWords(const BString& value, BString& partWord, bool isWholeWord = false, bool isFinalWord = false, bool useCallback = true)
    {
        

        Path words = database().words();

        std::vector<BString> tokens =
            value.tokenise(
                partWord,
                isFinalWord,
                isWholeWord
            );
            
        JSONPath json = *this;
        
        while (!json.isRoot() && 
                !json.parent().isRoot())

        {
           
            for (auto word : tokens)
            {
                Path wordPath = words[word];
                ++wordPath;
        
                ++(wordPath[
                    JSONPath::Sort::Id
                ]
                [json.id()]
                );
                
                wordPath[
                    JSONPath::Sort::Key
                ]
                [json.toKey()];
                
                
            }
            
            json = json.parent();
            
        }
        
    }

    void removeWords() {

        Path path = *this;
        Path strings = path[VALUE];
        bool remove =
            strings.hasData() &&
            strings.getData<bool>();

        if (remove) {
            Iterable parts(strings);

            BString partRemoveWords;

            for (auto it = parts.begin(); it != parts.end(); )
            {
                Index index;
                *it >> index;
                BString current =
                    strings[index].getStringData();

                ++it;

                removeWords(current, partRemoveWords, false, it == parts.end());

            }

        }
    }

    void removeWords(const BString& value, bool wholeWord)
    {

        BString partRemoveWords;
        removeWords(value, partRemoveWords, wholeWord, true);

    }

    void removeWords(const BString& value, BString& partRemoveWords, bool wholeWord, bool isFinalPart)
    {
        Path words = database().words();
        
        std::vector<BString> tokens =
            value.tokenise(
                partRemoveWords,
                isFinalPart,
                wholeWord
            );

        for (auto word : tokens)
        {
            JSONPath json = (*this);
        
            while (!json.isRoot() && 
                   !json.parent().isRoot())

            {
           
                for (auto word : tokens)
                {
                    Path wordPath = words[word];

        
                    if (--wordPath == 0)
                    {
                        words.clear(word);
                    }
                    else if (
                        --(wordPath
                            [JSONPath::Sort::Id]
                            [json.id()]
                        ) == 0
                    )
                    {
                        wordPath
                            [JSONPath::Sort::Id]
                            .clear(json.id());
                    
                        wordPath
                            [JSONPath::Sort::Key]
                            .clear(json.toKey());
                    }
                
                
                }
            
                json = json.parent();
            
            }
    

        }
        
    }

public:
    virtual void write(Authentication& auth, ostream& out, Index tabCount = 0)
    {

        Type type = JSONPath::type();

        Path path = *this;

        switch (type) {
        case Type::UNDEFINED:
            out << "undefined";
            break;
        case Type::NULL_:
            out << "null";
            break;
        case Type::BOOLEAN:
        case Type::INTEGER:
        case Type::NUMBER:
        {
            if (!path[VALUE].hasData())
                out << "null";
            else {
                BString value =
                    path[VALUE].getStringData();
                out << value;
            }
            break;
        }
        case Type::STRING:
        {
            Path strings = path[VALUE];
            Iterable iterable(strings);

            out << "\"";
            BString partWord;
            for (auto stack : iterable)
            {
                Index index;
                stack >> index;
                BString string =
                    strings[index].getStringData();

                string.escape(out, partWord);
            }


            out << "\"";



            break;
        }
        case Type::ARRAY:
        {
            out << "[";

            Index count = 0;

            path = getChildren();

            Iterable arrayIndexes(path);

            if (path.hasData())
                count = path.getData<Index>();

            if (count > 1) {
                out << "\n";
                out << tabs(tabCount + 1);
            }

            for (auto stack : arrayIndexes)
            {
                Index index;
                stack >> index;
                JSONPath item = (*this)[index];

                Index _tabCount = tabCount + 1;

                if (count == 1)
                    _tabCount--;

                if (item.type() == Type::UNDEFINED)
                {
                    out << "null";
                }
                else
                {
                    item.write(
                        auth,
                        out,
                        _tabCount
                    );
                }

                if (index < count)
                {
                    out << ",\n" << tabs(tabCount + 1);
                }
                
                if (index == count)
                    break;
            }

            if (count > 1) {
                out << "\n";
                out << tabs(tabCount);
            }

            out << "]";

            break;
        }
        case Type::OBJECT:
        {
            Path children = getChildren();

            if (children.isDeadEnd())
            {
                out << "{}";
                break;
            }

            out << "{";
            Index count = 0;

            out << "\n";

            BString key;
            for (Iterator iterator = begin(); iterator != end();)
            {
                key = *iterator;
                
                if (key == auth.userId())
                {
                    key = "my";
                }
                else if (database().users().contains(key))
                {
                    ++iterator;
                    continue;
                }
                

                ++count;

                out << tabs(tabCount + 1)
                    << "\""
                    << key.escape()
                    << "\": ";

                JSONPath value =
                    (*this)[*iterator];

                if (value.type() == Type::UNDEFINED)
                {
                    out << "null";
                }
                else
                {
                    value.write(auth, out, tabCount + 1);
                }
                
                if (++iterator != end())
                    out << ",\n";

            }



            if (count > 0) {
                out << "\n";
                out << tabs(tabCount);
            }

            out  << "}";
            break;
        }
        default:
            throw std::logic_error("JSONPath::write");
        }

    }

public:

    class Iterator {
    protected:
        JSONPath* _jsonPath; // The underlying pointer that the iterator wraps
        BString _item;
        Stack _stack;
        bool _isEnd = true;
        Path _children;
        Index _position;
    public:


        // Iterator traits (required for STL compatibility in C++17 and earlier)
        using iterator_category = std::forward_iterator_tag;
        using value_type        = BString;
        using difference_type   = std::ptrdiff_t;
        using reference         = const BString&;

        Iterator(JSONPath* path, bool isEnd = false)
            : _jsonPath(path)
        {

            if (isEnd) {
                _isEnd = true;
            }
            else {
                _children = _jsonPath->getChildren();
                _isEnd = !_children.next<Index>(_stack, _position);
                if (!_isEnd) {
                    _item = _jsonPath->getObjectProperty(_position);
                }
            }
        }


        // Dereference operator (*)
        reference operator*() const
        {
            return _item;
        }

        // Prefix increment operator (++)
        Iterator& operator++() {

            _isEnd = _isEnd or not
                     _children.next<Index>(
                         _stack,
                         _position
                     );

            if (!_isEnd)
                _item = _jsonPath->getObjectProperty(_position);

            return *this;
        }

        // Postfix increment operator (++)
        Iterator operator++(int) {
            Iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        friend bool operator == (
            const Iterator& a,
            const Iterator& b
        )
        {
            return  (a._isEnd == b._isEnd &&
                     a._jsonPath == b._jsonPath &&
                     a._stack == b._stack);
        }

        friend bool operator != (
            const Iterator& a,
            const Iterator& b
        )
        {
            return (a._isEnd != b._isEnd ||
                    a._jsonPath != b._jsonPath ||
                    a._stack != b._stack);
        }

        Index position() const {
            return _position;
        }


    };

    // Container methods to get iterators
    Iterator begin() {
        return Iterator(this);
    }

    // Points one past the last element
    Iterator end() {
        Iterator iterator(this, true);
        return iterator;
    }

};


// Declared in JSONDatabase.hpp
JSONPath JSONDatabase::json() const
{
    return _json;
}

// Declared in JSONDatabase.hpp
JSONPath JSONDatabase::origin(
    BeeFishAuthentication::Authentication& auth,
    const BString& origin
)
{
    return JSONPath::fromString(
        auth,
        *this,
        origin,
        "POST"
    );
}

// Declared in JSONDatabase.hpp
void JSONDatabase::log(
    BeeFishAuthentication::Authentication& auth,
    ostream& log,
    const BString& path,
    bool endl
)
{
    if (&log != &cnull)
    {
        log << BeeFishDate::getDateTime()
            << " "
            << path;
            
        if (endl)
            log << std::endl;
        else
            log << flush;
            
    }
}

// Declared in JSONDatabase.hpp
void JSONDatabase::log(
    BeeFishAuthentication::Authentication& auth,
    ostream& log,
    JSONPath& path,
    bool endl
)
{
    if (&log != &cnull)
    {
        JSONDatabase::log(
            auth,
            log,
            path.toString(auth),
            endl
        );
    }
}


PowerEncoding& operator << (PowerEncoding& output, const JSONPath& json)
{
    return output << json.id();
}




}



#endif
