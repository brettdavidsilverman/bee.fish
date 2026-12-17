#ifndef BEE_FISH__QUERY__ITERABLE_HPP
#define BEE_FISH__QUERY__ITERABLE_HPP

#include "../Database/Database.hpp"
#include "../Authentication/authentication.h"
#include "QueryBase.hpp"

namespace BeeFishQuery {

using namespace std;
using namespace BeeFishPowerEncoding;
using namespace BeeFishDatabase;
using namespace BeeFishAuthentication;

class Iterable
{
protected:
    BeeFishAuthentication::
    Authentication& _auth;
    JSONDatabase* _database;
    PathBase* _path;
    const JSONPath::Sort _sort;
    
public:
    typedef BeeFishDatabase::Iterable::Iterator _Iterator;
    
    Iterable(
        BeeFishAuthentication::
        Authentication& auth,
        JSONDatabase& database,
        const PathBase& path,
        JSONPath::Sort sort
    ) :
        _auth(auth),
        _database(&database),
        _path(path.copy()),
        _sort(sort)
    {

    }

    Iterable(const Iterable& source) :
        _auth(source._auth),
        _database(source._database),
        _path(source._path->copy()),
        _sort(source._sort)
    {
    }
    
    Iterable(
        BeeFishAuthentication::
            Authentication& auth,
        JSONDatabase& database,
        const BeeFishQuery::Statement& statement
    )
    :
        Iterable(
             auth,
             database,
             statement
                 .expression()
                 .getPath(),
             statement
                 .expression()
                 .sort()
        )
    {
    }

/*
    Index count()
    {
        Index count = 0;

        IdIterable iterable(*_path);
        IdIterator it(iterable);

        while (!it._isEnd) {

            Stack parent = *it;

            IdIterator
                iterator = it;

            ++iterator;
            if (!iterator._isEnd)
            {

                Stack child = *iterator;

                if (!startsWith(
                            parent,
                            child
                        )
                   )
                {
                    ++count;
                }
                
            }
            else
            {
                ++count;
            }
            
            it = iterator;

        }

        return count;
    }
    
*/
    Index countQuick()
    {
        Index count = 0;

        BeeFishDatabase::Iterable iterable(*_path);
        _Iterator it(iterable);
        while (!it._isEnd)
        {
            it++;
            count++;
        }
        
        return count;
    }
    
    Index count()
    {
        Index count = 0;
        BeeFishDatabase::Iterable iterable(*_path);
        _Iterator it(iterable);
        while (!it._isEnd)
        {
            BeeFishDatabase::Id id;
            *it >> id;
            Index parent =
                JSONPath
                ::getIndexFromId(
                    *_database,
                    id
                );

            _Iterator iterator = it;

            ++iterator;

            if (!iterator._isEnd)
            {
                BeeFishDatabase::Id id;
                *iterator >> id;

                Index child =
                    JSONPath
                    ::getIndexFromId(
                        *_database,
                        id
                    );

                if (!isChild(parent, child))
                {
                    count++;
                }
            }
            else
            {
                count++;
            }


            it = iterator;
        }
        
        return count;
    }
    
    bool isChild(Index parent, Index child)
    {
        Path path(*_database, child);
        while (!path.isRoot())
        {
            if (path.index() == parent)
                return true;
                
            Index index = 
                path
                .getBranch()
                ._parent;
                
            path = JSONPath(
                *_database,
                index
            );
        }
        
        return false;
    }
    
    /*
    BString toString(Key& key, Index& index) const
    {
        key.reset();
        
        index = JSONPath::getIndexFromKey(
            key
        );

        JSONPath path(
            *_database,
            index
        );
        
        return
            path
            .toString(_auth);
    }
    */
    static bool startsWith(
        Stack& parent,
        Stack& child
    )
    {
        parent.reset();
        child.reset();

        bool bit = parent.readBit();
        if (child.peekBit() != bit)
            return false;
        child.readBit();


        bool next;
        parent >> next;

        if (!child.contains(next))
            return false;

        child >> next;


        while (next)
        {

            
            Index order;
            parent >> order;
            
            if (!child.contains(order))
                return false;
                    
            child >> order;

            Type type;
            parent >> type;

            if (!child.contains(type))
                return false;
                
            child >> type;

            if (type == Type::INTEGER)
            {
                Index index;
                parent >> index;
                if (!child.contains(index))
                    return false;
                child >> index;
            }
            else
            {
                BString value;

                parent >> value;

                if (!child.contains(value))
                    return false;

                child >> value;
            }

            parent >> next;

            if (!next)
                break;

            if (!child.contains(next))
                return false;

            child >> next;

        }

        return true;
    }

    virtual ~Iterable()
    {
        delete _path;
    }
    
    class Iterator
    {
    protected:
        const Iterable* _container = nullptr;
        BString _value;
        Index _index;

        BeeFishDatabase::Iterable*
            _iterable = nullptr;
        
        _Iterator* 
            _iterator = nullptr;
            
    public:
        
        // Iterator traits (required for STL compatibility in C++17 and earlier)
        using iterator_category = std::forward_iterator_tag;
        using value_type        = BString;
        using difference_type   = std::ptrdiff_t;
        using pointer           = const BString*;
        using reference         = const BString&;
        
        Iterator()
        {
        }
        
        Iterator(const Iterable* container)
        :
            _container(container)
        {
        }
        
        Iterator(
            const Iterable& iterable
        ) :
            _container(&iterable)
        {
            _iterable =
                new BeeFishDatabase::Iterable(
                    *iterable._path
                );
                
                
             _iterator =
                    new _Iterator(
                         *_iterable
                    );
            switch (iterable._sort._value)
            {
            case JSONPath::Sort::Id:

                setValueById(
                    _container->_auth,
                    *_container->_database,
                    _index,
                    _value, 
                    *_iterator
                );
                
                break;
            case JSONPath::Sort::Key:
            
                setValueByKey(
                    _container->_auth,
                    *_container->_database,
                    _index,
                    _value, 
                    *_iterator
                );
                
                break;
            };
            
        }
        
        Iterator(const Iterator& source)
        :
            _container(source._container),
            _value(source._value),
            _index(source._index)
        {
            _iterable = nullptr;
                 
            if (source._iterator)
                _iterator = new _Iterator(*source._iterator);
            else
                _iterator = nullptr;
                
        }
        
        Iterator(
            const Iterable& iterable,
            Index from
        ) :
            _container(&iterable)
            
        {
            
            JSONPath json(*_container->_database, from);
            
            _iterable = new BeeFishDatabase::Iterable(*iterable._path);
            
            Stack stack =
                iterable._sort.getStack(json);
                
            _iterator =
                new _Iterator(*_iterable, stack);

                
            setValue();
            
            
        }
        
        virtual ~Iterator()
        {
            if (_iterator)
                delete _iterator;

            if (_iterable)
                delete _iterable;
                
        }
        
        void setValue()
        {
            switch (_container->_sort._value)
            {
            case JSONPath::Sort::Id:
            {
                setValueById(
                    _container->_auth,
                    *_container->_database,
                    _index,
                    _value, 
                    *_iterator
                );
                
                break;
            }
            case JSONPath::Sort::Key:
            {
                setValueByKey(
                    _container->_auth,
                    *_container->_database,
                    _index,
                    _value, 
                    *_iterator
                );
                
                break;
            }
            };
        }
        
        
        Index index() const
        {
            return _index;
        }
        
        // Dereference operator (*)
        reference operator*() const
        {
            return _value;
        }

        pointer operator->() const
        {
            return &_value;
        }
        
        // Prefix increment operator (++)
        Iterator& operator++() {
            ++(*_iterator);
            
                            
            setValue();
            
            return *this;
        }

        // Postfix increment operator (++)
        Iterator operator++(int)
        {
            Iterator tmp = *this;
            ++(*this);
            return tmp;
        }
        
        Iterator& operator = (const Iterator& source)
        {
            if (_iterator)
                delete _iterator;
                
            if (_iterable)
                delete _iterable;

            _iterable = nullptr;
                
            if (source._iterator)
                _iterator = new _Iterator(*source._iterator);
            else
                _iterator = nullptr;
                
            _container = source._container;
            _value = source._value;
            _index = source._index;

            return *this;
        }
        
        JSONPath jsonPath(_Iterator& iterator)
        {
            BeeFishDatabase::Id id;
            *iterator >> id;
            Index index = 
                JSONPath::getIndexFromId(
                    *_container->_database,
                    id
                );

            return 
                JSONPath(
                    *_container
                    ->_database,
                    index
                );
                
        }

        BString toKey()
        {
            return _iterator->toKey();
        }

        friend bool operator == (
            const Iterator& a,
            const Iterator& b
        )
        {
            bool aIsEnd = true;
            
            if (a._iterator)
                aIsEnd = a._iterator->_isEnd;
                
            bool bIsEnd = true;
            
            if (b._iterator)
                bIsEnd = b._iterator->_isEnd;
            
            return aIsEnd == bIsEnd;

        }

        friend bool operator != (
            const Iterator& a,
            const Iterator& b
        )
        {

            bool aIsEnd = true;
            
            if (a._iterator)
                aIsEnd = a._iterator->_isEnd;
                
            bool bIsEnd = true;
            
            if (b._iterator)
                bIsEnd = b._iterator->_isEnd;

            return aIsEnd != bIsEnd;

        }
        
        static BString toString(
            BeeFishAuthentication::Authentication& auth, 
            JSONDatabase& database, 
            Key& key,
            Index& index
        )
        {
            key.reset();
        
            index = JSONPath::getIndexFromKey(
                key
            );

            JSONPath path(
                database,
                index
            );
        
            return
                path
                .toString(auth);
        }
        
        static BString toString(
            BeeFishAuthentication::Authentication& auth,
            JSONDatabase& database,
            BeeFishDatabase::Id& id, 
            Index& index
        )
        {
            index = JSONPath::getIndexFromId(
                database,
                id
            );

            JSONPath path(
                database,
                index
            );
        
            return
                path
                .toString(auth);
        }

        // By Key
        void setValueByKey(
            BeeFishAuthentication::Authentication& auth, 
            JSONDatabase& database,
            Index& index,
            BString& value, 
            _Iterator& iterator)
        {

            value.clear();
            while (!iterator._isEnd) {

            
                Key parent =
                    *iterator;

                _Iterator it = iterator;

                ++it;

                if (!it._isEnd)
                {

                    Key child = *it;

                    if (!Iterable::startsWith(
                            parent,
                            child
                        )
                    )
                    {
                        BString _value =
                            toString(auth, database, parent, _index);
                            
                        if (URL(_value).path() != "/")
                        {
                            value = _value;
                            break;
                        }
                    }
                }
                else
                {
                    BString _value =
                        toString(auth, database, parent, _index);
                    
                    if (URL(_value).path() != "/")
                    {
                        value = _value;
                        break;
                    }
                }


                iterator = it;
            }


        }

        // By Id
        void setValueById(
            BeeFishAuthentication::Authentication& auth, 
            JSONDatabase& database,
            Index& index,
            BString& value,
            _Iterator& iterator
        )
        {
            value.clear();
    
            Path ids = database.ids();
            
            while (!iterator._isEnd)
            {
                Path id = ids;
                id << *iterator;
    
                Index parentIndex;
                id.getData(parentIndex);
                    
                _Iterator
                    it = iterator;

                ++it;

                if (!it._isEnd)
                {
                    
                    Path id = ids;
                    id << *it;

                    Index childIndex;
                    id.getData(childIndex);
                        
                    if (!Path(database, childIndex)
                        .startsWith(parentIndex))
                    {
                        BString url =
                            JSONPath(
                                database,
                                parentIndex
                            )
                            .toString(
                                auth
                            );
                        
                        if (URL(url).path() != "/") {
                            value = url;
                            index = parentIndex;
                            break;
                        }
                    }
                }
                else
                {
                    BString url =
                        JSONPath(
                            database,
                            parentIndex
                        )
                        .toString(
                            auth
                        );
                            
                    if (URL(url).path() != "/") {
                        value = url;
                        index = parentIndex;
                        break;
                    }
                }


                iterator = it;
            }


        }
        
    };

    virtual Iterator begin()
    {
        return Iterator(*this);
    }

    virtual Iterator begin(
        Index from
    ) const
    {
        return Iterator(*this, from);
    }


    // Points one past the last element
    Iterator end()
    {
        return Iterator();
    }

    /*
    virtual ReverseIterator rbegin()
    {
        return ReverseIterator(*this);
    }

    // Points one past the last element
    ReverseIterator rend()
    {
        return ReverseIterator();
    }
    */
};

}
#endif