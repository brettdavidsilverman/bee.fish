#ifndef BEE_FISH_QUERY_BASE_HPP
#define BEE_FISH_QUERY_BASE_HPP

#include <string>
#include <vector>
#include <iostream>
#include <sstream>
#include <ostream>
#include <chrono>

#include "version.h"
#include "../parser/parser.h"
#include "../Database/Database.hpp"
#include "NotPath.hpp"
#include "AndPath.hpp"
#include "OrPath.hpp"
#include "WordPath.hpp"

namespace BeeFishQuery {

using namespace BeeFishBString;
using namespace BeeFishParser;

typedef Path Words;
typedef Path Bounds;


class Blankspace : public Or
{
public:
    Blankspace() : Or(
            new Character(" "),
            new Character("\t"),
            new Character("\r"),
            new Character("\n")
        )
    {
    }
};

class Blankspaces : public Repeat<Blankspace>
{
public:
    Blankspaces(Index count = 0) : Repeat(count)
    {
    }

};

class Operator : public BeeFishParser::Or
{
protected:
    const BString _word;
    const BString _letter;

public:
    Operator(
        const BString& word,
        const BString& letter
    ) : BeeFishParser::Or(
            new BeeFishParser::CIWord(word),
            new Character(letter)
        ),
        _word(word),
        _letter(letter)
    {
    }

    friend ostream& operator <<
    (
        ostream& output,
        const Operator& _operator
    )
    {
        _operator.write(output);
        return output;
    }

    virtual void write(ostream& output, Size tabs = 0)
    const
    {
        output << _word;
    }

};

class And : public Operator
{
public:
    And() : Operator("and", "+")
    {
    }

};

class Or : public Operator
{
public:
    Or() : Operator("or", "|")
    {
    }

};

class Not : public Operator
{
public:
    Not() : Operator("not", "!")
    {
    }

};

class Seperator : public BeeFishParser::Or
{
public:
    Seperator() : BeeFishParser::Or(
            new Character(" "),
            new Character("\t"),
            new Character("\r"),
            new Character("\n"),
            new Character("+"),
            new Character("|"),
            new Character("!"),
            new Character("("),
            new Character(")"),
            new Character("$"),
            new Character(";")
        )
    {
    }

};

class WordCharacter : public BeeFishParser::Not
{
public:
    WordCharacter() :
        BeeFishParser::Not(
            new Seperator()
        )
    {
    }
};

class Word : public BeeFishParser::Capture
{
public:
    Word(): Capture(
            new Repeat<WordCharacter>(1)
        )
    {
    }

    virtual void success()
    override
    {
        if (value() == "and" ||
                value() == "or" ||
                value() == "not")
        {
            Capture::fail();
        }
        else
            Capture::success();
    }

};

class AndOr : public BeeFishParser::Or
{
public:
    BeeFishQuery::And* _and;
    BeeFishQuery::Or* _or;

public:
    AndOr() : Or(
            _and = new BeeFishQuery::And(),
            _or = new BeeFishQuery::Or()
        )
    {
    }

    virtual void write(ostream& output, Size tabs = 0)
    const
    {
        output << (*_item);
    }

    friend ostream& operator <<
    (
        ostream& output,
        const AndOr& andOr
    )
    {
        andOr.write(output);
        return output;
    }



};



class Expression : public BeeFishParser::Capture
{
    
    
    class Item
    {
    public:
        enum class Type {
            And,
            Or,
            Not,
            Word,
            Expression,
            Iterable
        } _type;

        Item(Type type) :
            _type(type)
        {
        }
        
        virtual ~Item()
        {
        }
        
        virtual void write(ostream& output) const
        {
        }
    
        friend ostream& operator << (
            ostream& output,
            const Item& item
        )
        {
            item.write(output);
            return output;
        }
    
    };

    class WordItem : public Item
    {
    public:
        BString _word;

        WordItem(
            Expression& expression,
            BString& word
        ) :
            Item(Type::Word),
            _word(word)
        {
            IterableItem* iterable = new IterableItem(
                new BeeFishQuery::WordPath(
                    expression._words,
                    _word,
                    expression.sort()
                ),
                _word
            );
            
            
            expression.push_back(iterable);
            
            delete this;
            
        }
        
        
    };
    
    class AndItem : public Item
    {
    public:

        AndItem(Expression& expression) :
            Item(Item::Type::And)
        {
            expression.push_back(this);
        }
        
        virtual void write(ostream& output) const
        override
        {
            output << "and";
        }
    };
    
    class OrItem : public Item
    {
    public:

        OrItem(Expression& expression) :
            Item(Item::Type::Or)
        {
            expression.push_back(this);
        }
        
        virtual void write(ostream& output) const
        override
        {
            output << "or";
        }
        
    };
    
    class NotItem : public Item
    {
    public:

        NotItem(
            Expression& expression
        ) :
            Item(Item::Type::Not)
        {
            Items& stack = expression._stack;
            
            if (stack.size() > 0)
            {
                Item* top = stack[stack.size() - 1];
                if (top->_type == Item::Type::Not)
                {
                    stack.pop_back();
                    delete top;
                    delete this;
                    return;
                }
                
            }
            
            expression.push_back(this);
        }

    };
    
    class ExpressionItem : public Item
    {
    public:

        ExpressionItem(
            Expression& expression,
            Expression* bracketedExpression
        ) :
            Item(Item::Type::Expression)
        {
        
            IterableItem* item =
                 (IterableItem*)
                 bracketedExpression->_stack[0];
            
            item->_text = 
                BString("(") +
                item->_text + 
                BString(")");
            
            bracketedExpression->_stack.pop_back();
            
            expression.push_back(item);
            
            delete this;
        }
        
    };
    
    class IterableItem : public Item
    {
    public:
        PathBase* _iterable = nullptr;
        
        BString _text;
        
        IterableItem(PathBase* iterable, const BString& text) :
            Item(Item::Type::Iterable),
            _iterable(iterable),
            _text(text)
        {
        }
        
        virtual ~IterableItem()
        {
            if (_iterable)
                 delete _iterable;
        }
        
        virtual void write(ostream& output) const
        override
        {
            output << _text;
        }
        
    };


    class LoadOnDemandExpression :
        public LoadOnDemand<Expression>
    {
    protected:
        Expression* _parent;
        
    public:
        LoadOnDemandExpression(Expression* parent) :
            LoadOnDemand<Expression>(),
            _parent(parent)
        {
        }
        
        virtual Expression* createItem() {
            return new Expression(
                *_parent->_database,
                _parent->_words,
                _parent->_bounds,
                _parent->sort()
            );
        }
    };
    
    class Token : public BeeFishParser::Or
    {
    protected:
        LoadOnDemandExpression* _loadOnDemand1;
        LoadOnDemandExpression* _loadOnDemand2;
        BeeFishQuery::Word* _word;
    public:
        Token(Expression* expression) :
        Or(
            new Invoke(
                new BeeFishQuery::Word(),
                [expression](Match* match)
                {
                    new WordItem(
                        *expression,
                        match->value()
                    );
                    
                    return true;
                }
            ),
            new Invoke(
                new BeeFishQuery::Not(),
                [expression, this](Match* match)
                {
                    new NotItem(
                        *expression
                    );
                    return true;
                }
            ),
            
            new Invoke(
                new BeeFishQuery::And(),
                [expression](Match* match)
                {
                    new AndItem(*expression);
                    return true;
                }
            ),
            new Invoke(
                new BeeFishQuery::Or(),
                [expression](Match* match)
                {
                    new OrItem(*expression);
                    return true;
                }
            ),
            new Invoke(
                new BeeFishParser::And(
                    new Character('('),
                    _loadOnDemand2=
                    new LoadOnDemandExpression(expression),
                    new Character(')')
                ),
                [expression, this](Match* match)
                {
                    new ExpressionItem(
                        *expression,
                        _loadOnDemand2->item()
                    );
                    return true;
                }
            )

        )
        {
        }
    };


    class TokenAndBlankspace : public BeeFishParser::And
    {

    public:
    
        TokenAndBlankspace() {
            throw logic_error("Query::TokenAndBlankspace private constructor");
        }

        TokenAndBlankspace(Expression* expression) : And(
                new Token(expression),
                new Blankspaces()
            )
        {
        }
    };

    class Tokens : public Repeat<TokenAndBlankspace>
    {
    protected:
        Expression* _expression;
        vector<Match*> _delete;
    public:
        Tokens(Expression* expression) :
            Repeat(),
            _expression(expression)
        {
        }
        
        virtual ~Tokens()
        {
            for (auto match : _delete)
                delete match;
        }

        virtual TokenAndBlankspace* createItem() override {

            if (_item)
                delete _item;

            TokenAndBlankspace* item =
                new TokenAndBlankspace(_expression);

            if (_parser)
                item->setup(_parser);

            return item;
        }
        
        virtual void matchedItem(TokenAndBlankspace *match)
        {
            ++_matchedCount;

            _delete.push_back(_item);
            
            _item = nullptr;
        }

    };

public:
    
    using Match::write;
    
    class Items : public vector<Item*>
    {
    public:
        Items() : vector<Item*>() 
        {
        }
        
    } _stack;
    
    JSONDatabase* _database;
    Path _words;
    Path _bounds;
    Path _root;
    
private:
    JSONPath::Sort _sort;
    
public:
    
    Expression()
    {
        throw logic_error("Query::Expression private constructor");
    }
    
    Expression(
        JSONDatabase& database,
        Path words,
        Path bounds,
        JSONPath::Sort sort
    ) :
        Capture(),
        _database(&database),
        _words(words),
        _bounds(bounds),
        _root(database.json()),
        _sort(sort)
    {
        setupMatch();
    }
    
    Expression(
        JSONPath path,
        JSONPath::Sort sort
    ) :
        Capture(),
        _database(&path.database()),
        _words(path.database().words()),
        _bounds(path.database().objects()[path.index()][sort]),
        _root(path),
        _sort(sort)
    {
        setupMatch();
        
    }
    
    void setupMatch()
    {
        _match = new BeeFishParser::And(
            new Blankspaces(),
            new Tokens(this),
            new Optional(
                new Character("$")
            )
        );
    }
    
/*
    Expression(
        JSONPath path,
        const BString& query,
        JSONPath::Sort sort
    ) :
        Expression(path, sort)
    {
        Parser parser(*this);
        parser.read(query);
        parser.eof();
        
        if (!parser.matched())
        {
            throw runtime_error(parser.getError());
        }
    }
*/
    
    
    friend ostream& operator << (
        ostream& output,
        const Expression& expression
    )
    {
        expression.write(output);
        return output;
    }
    
    virtual void write(
        ostream& output
    ) const
    {
        for (const auto& item : _stack)
        {
            output << *item;
        }
    }
    
    virtual void success()
    override
    {
        if (_stack.size() != 1 ||
            _stack[0]->_type != Item::Type::Iterable)
            fail();
        else
            Match::success();
    }
    
    virtual ~Expression()
    {
        for (auto item : _stack)
            delete item;
    }
    

    void push_back(Item* item)
    {
        if (_stack.size() >= 1 && 
            (item->_type == Item::Type::And ||
            item->_type == Item::Type::Or))
        {
            Item* top = _stack[_stack.size() - 1];
            if (top->_type == Item::Type::And ||
                top->_type == Item::Type::Or)
            {
                delete top;
                _stack.pop_back();
            }
         }
        _stack.push_back(item);
    }
    
    void push_back(IterableItem* right)
    {
        
        Item::Type type = Item::Type::And;
        IterableItem* left = nullptr;
            
        if (_stack.size() == 0)
        {
            _stack.push_back(right);

            return;
        }
        
        if (_stack.size() >= 1)
        {
            Item* top = _stack[_stack.size() - 1];
            if (top->_type == Item::Type::Not)
            {
                delete top;
                _stack.pop_back();
                
                IterableItem* item
                = new IterableItem(
                    new NotPath(
                        *right->_iterable,
                        _bounds
                    ),
                    BString("not ") +
                    right->_text
                );
                
                delete right;
                
                right = item;
                
                if (_stack.size() == 0)
                {
                    _stack.push_back(right);
                    return;
                }
                
            }
        }
        
        if (_stack.size() == 1)
        {
            left =
                (IterableItem*)
                _stack[_stack.size() - 1];
                
            type = Item::Type::And;
            _stack.pop_back();
        }
        else if (_stack.size() >= 2)
        {
            Item* op = _stack[_stack.size() - 1];
                
            if (op->_type == Item::Type::And ||
                op->_type == Item::Type::Or)
            {
                type = op->_type;
                _stack.pop_back();
                delete op;
                left =
                    (IterableItem*)
                        _stack
                        [_stack.size() - 1];
                _stack.pop_back();
            }
        }
                    
        Item* iterable;
        
        if (type == Item::Type::And)
        {
            BString text = BString("(") +
                 left->_text +
                 BString(" and ") +
                 right->_text +
                 BString(")");
                 
            iterable = new IterableItem(
                new AndPath(
                    *left->_iterable,
                    *right->_iterable
                ),
                text
            );
            
            
        }
        else
        {
            BString text = "(" +
                 left->_text +
                 BString(" or ") +
                 right->_text +
                 BString(")");
                 
            iterable = new IterableItem(
                new OrPath(
                    *left->_iterable,
                    *right->_iterable
                ),
                text
            );
        }

        delete left;
        delete right;
            
        _stack.push_back(iterable);
            
    }
    
    AndPath getPath() const
    {

        IterableItem* item =
            (IterableItem*)
            _stack[0];
            
        return AndPath(
            *item->_iterable,
            _bounds
        );
        
    }
    
    JSONPath::Sort sort() const
    {
        return _sort;
    }
            
    void setSort(JSONPath::Sort sort)
    {
        
        _bounds = 
            _database
            ->objects()
            [_root.index()]
            [sort];
            
        _sort = sort;
    }

};


class Statement : public BeeFishParser::Capture
{
public:

   // Capture* _capture;
    Expression* _expression;

public:
    
    Statement(JSONPath path, JSONPath::Sort sort) :
        BeeFishParser::Capture()
    {
        _expression =
            new Expression(path, sort);
                    
        _match = new BeeFishParser::And(
            new Optional(
                new Blankspaces()
            ),
            new Optional(
                new Sort(_expression)
            ),
            _expression,
            new Optional(
                new Blankspaces()
            ),
            new Optional(
                new Character("$")
            ),
            new Optional(
                new Blankspaces()
            ),
            new Optional(
                new Character(";")
            )
        );
    }
    
    Statement(
        const JSONPath& path,
        const BString& statement,
        JSONPath::Sort sort
    )
    : Statement(path, sort)
    {
        Parser parser(*this);
        parser.read(statement);
        parser.eof();
        
        if (!parser.matched())
        {
            throw runtime_error(parser.getError());
        }
    }
/*
    virtual BString& value()
    override
    {
        return _capture->value();
    }

    virtual const BString& value() const
    override
    {
        return _capture->value();
    }
    */
    Expression& expression()
    {
        return *_expression;
    }
    
    const Expression& expression() const
    {
        return *_expression;
    }
    
    JSONPath::Sort sort() const
    {
        return _expression->sort();
    }
    
    class Sort : public BeeFishParser::And
    {
        Expression* _expression;
        BeeFishParser::Or* _sort;
        
    public:
        Sort(Expression* expression) :
            BeeFishParser::And(
                _sort = new BeeFishParser::Or(
                    new BeeFishParser::CIWord("key"),
                    new BeeFishParser::CIWord("id")
                )
            ),
            _expression(expression)
        {
        }
        
        virtual void success()
        override
        {
            _expression->setSort(
                JSONPath::Sort(
                    JSONPath::Sort::_Sort
                    (_sort->_index)
                )
            );
        }
    };
    

};


}

#endif