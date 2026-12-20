// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_detail.hpp"
#include <algorithm>
#include <cctype>
#include <functional>

namespace algoplasma::geometry::implicit::detail {
namespace {
bool alpha(char c) {return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
bool digit(char c) {return c>='0'&&c<='9';}
bool name(const std::string& text) {
    return !text.empty()&&text.size()<=Limits::numeric_bytes&&alpha(text.front())&&
        std::all_of(text.begin()+1,text.end(),[](char c){return alpha(c)||digit(c);});
}
const std::map<std::string,Op> builtins={{"sin",Op::Sin},{"cos",Op::Cos},{"tan",Op::Tan},
    {"exp",Op::Exp},{"log",Op::Log},{"sqrt",Op::Sqrt},{"abs",Op::Abs},
    {"min",Op::Min},{"max",Op::Max},{"pow",Op::Power}};
bool reserved(const std::string& text,Coordinates coordinates) {
    return builtins.count(text)||text=="pi"||text=="x"||text=="y"||text=="z"||
        text=="r"||text=="theta"||text=="and"||text=="or"||text=="not"||
        (coordinates==Coordinates::RPhiZ&&text=="phi");
}
std::vector<Token> lex(const std::string& text,const std::string& location) {
    if(text.size()>Limits::expression_bytes)fail("EXPRESSION_BUDGET","expression exceeds 16384 bytes",location);
    std::vector<Token> tokens;
    for(std::size_t i=0;i<text.size();) {
        if(std::isspace(static_cast<unsigned char>(text[i]))) {++i;continue;}
        auto start=i;
        if(alpha(text[i])) {while(i<text.size()&&(alpha(text[i])||digit(text[i])))++i;}
        else if(digit(text[i])||text[i]=='.') {
            bool digits=false;
            while(i<text.size()&&digit(text[i])) {digits=true;++i;}
            if(i<text.size()&&text[i]=='.') {++i;while(i<text.size()&&digit(text[i])) {digits=true;++i;}}
            if(!digits)fail("NUMBER_SYNTAX","decimal requires digits",location+"@"+std::to_string(start));
            if(i<text.size()&&(text[i]=='e'||text[i]=='E')) {
                ++i;if(i<text.size()&&(text[i]=='+'||text[i]=='-'))++i;
                auto exponent=i;while(i<text.size()&&digit(text[i]))++i;
                if(i==exponent)fail("NUMBER_SYNTAX","decimal exponent requires digits",location+"@"+std::to_string(start));
            }
        } else {
            const std::string symbols="+-*/^(),<>!&|";
            if(symbols.find(text[i])==std::string::npos)fail("EXPRESSION_SYNTAX","unsupported character",location+"@"+std::to_string(i));
            char c=text[i++];
            if((c=='&'||c=='|')&&i<text.size()&&text[i]==c)++i;
        }
        if(tokens.size()>=Limits::tokens_per_expression)fail("TOKEN_BUDGET","expression exceeds 4096 tokens",location);
        tokens.push_back({text.substr(start,i-start),start});
    }
    return tokens;
}
// Shared by the entire compile call: source expansion can suspend an expression
// parser inside deeply nested parentheses, so separate per-source limits do not
// bound the number of simultaneously active parser/expansion frames.
class ParseActivity {
public:
    class Frame {
    public:
        Frame(ParseActivity& activity,const std::string& location):activity(activity) {
            if(activity.active>=Limits::active_parse_frames)
                fail("AST_BUDGET","shared active parse/dependency frames exceed 256",location);
            ++activity.active;
        }
        ~Frame(){--activity.active;}
        Frame(const Frame&)=delete;
        Frame& operator=(const Frame&)=delete;
    private:
        ParseActivity& activity;
    };
private:
    std::size_t active=0;
};
class Stream {
public:
    Stream(std::vector<Token> tokens,std::string location):tokens(std::move(tokens)),location(std::move(location)){}
    std::string peek() const {return pos<tokens.size()?tokens[pos].text:"";}
    std::size_t offset() const {return pos<tokens.size()?tokens[pos].offset:(tokens.empty()?0:tokens.back().offset+tokens.back().text.size());}
    std::string where() const {return location+"@"+std::to_string(offset());}
    bool accept(const std::string& text) {if(peek()==text){++pos;return true;}return false;}
    Token take() {if(pos==tokens.size())fail("EXPRESSION_SYNTAX","unexpected end of expression",where());return tokens[pos++];}
    void require(const std::string& text) {if(!accept(text))fail("EXPRESSION_SYNTAX","expected '"+text+"'",where());}
    void end() {if(pos!=tokens.size())fail("EXPRESSION_SYNTAX","unexpected token: "+peek(),where());}
    void depth(std::size_t value) const {if(value>Limits::ast_depth)fail("AST_BUDGET","expression/dependency depth exceeds 128",where());}
    std::vector<Token> tokens;
    std::string location;
    std::size_t pos=0;
};
class Expression : public Stream {
public:
    Expression(Definition& d,ParseActivity& activity,std::vector<Token> tokens,std::string location,
               std::function<std::size_t(const std::string&,const std::string&)> resolve,SourceRecord& record)
        :Stream(std::move(tokens),std::move(location)),definition(d),activity(activity),resolve(std::move(resolve)),record(record){}
    std::size_t parse(int precedence=0,std::size_t nesting=1) {
        ParseActivity::Frame frame(activity,where());
        depth(nesting);auto token=take();std::size_t left;
        if(token.text=="-"||token.text=="+") {
            auto child=parse(30,nesting+1);
            left=token.text=="-"?node(Op::Negate,child,0,token):child;
        } else if(token.text=="(") {left=parse(0,nesting+1);require(")");}
        else if(digit(token.text.front())||token.text.front()=='.') {
            decimal(token.text,location+"@"+std::to_string(token.offset));left=node(Op::Number,0,0,token);
        } else if(token.text=="pi")left=node(Op::Pi,0,0,token);
        else if(builtins.count(token.text)) {
            require("(");auto a=parse(0,nesting+1);auto op=builtins.at(token.text);std::size_t b=0;
            if(op==Op::Min||op==Op::Max||op==Op::Power) {require(",");b=parse(0,nesting+1);}
            require(")");left=node(op,a,b,token);
        } else if(alpha(token.text.front())) {
            std::array<std::string,3> coordinates=definition.input.coordinates==Coordinates::XYZ?
                std::array<std::string,3>{"x","y","z"}:
                std::array<std::string,3>{"r",definition.input.coordinates==Coordinates::RPhiZ?"phi":"theta","z"};
            auto coordinate=std::find(coordinates.begin(),coordinates.end(),token.text);
            if(coordinate!=coordinates.end()) {
                left=node(Op::Coordinate,0,0,token);definition.nodes[left].coordinate=static_cast<int>(coordinate-coordinates.begin());
            } else {
                auto root=resolve(token.text,location+"@"+std::to_string(token.offset));
                if(std::find(record.dependencies.begin(),record.dependencies.end(),token.text)==record.dependencies.end())
                    record.dependencies.push_back(token.text);
                left=node(Op::Reference,root,0,token);
            }
        } else fail("EXPRESSION_SYNTAX","expected expression",location+"@"+std::to_string(token.offset));
        while(true) {
            auto text=peek();int next=text=="+"||text=="-"?10:text=="*"||text=="/"?20:text=="^"?40:-1;
            if(next<precedence)break;
            auto operation=take();auto right=parse(next+(text=="^"?0:1),nesting+1);
            auto op=text=="+"?Op::Add:text=="-"?Op::Subtract:text=="*"?Op::Multiply:text=="/"?Op::Divide:Op::Power;
            left=node(op,left,right,operation);
        }
        return left;
    }
private:
    std::size_t node(Op op,std::size_t a,std::size_t b,const Token& token) {
        if(definition.nodes.size()+definition.logic.size()>=Limits::total_nodes)fail("NODE_BUDGET","definition exceeds 32768 AST nodes",location);
        Node result;result.op=op;result.a=a;result.b=b;result.token=token.text;result.offset=token.offset;
        result.location=location+"@"+std::to_string(token.offset);
        if(op==Op::Coordinate)result.constant=false;
        else if(op!=Op::Number&&op!=Op::Pi) {
            result.depth=definition.nodes[a].depth+1;result.constant=definition.nodes[a].constant;
            if(op==Op::Add||op==Op::Subtract||op==Op::Multiply||op==Op::Divide||op==Op::Power||op==Op::Min||op==Op::Max) {
                result.depth=std::max(result.depth,definition.nodes[b].depth+1);
                result.constant=result.constant&&definition.nodes[b].constant;
            }
        }
        depth(result.depth);definition.nodes.push_back(std::move(result));return definition.nodes.size()-1;
    }
    Definition& definition;
    ParseActivity& activity;
    std::function<std::size_t(const std::string&,const std::string&)> resolve;
    SourceRecord& record;
};
class RuleParser : public Stream {
public:
    RuleParser(Definition& d,ParseActivity& activity,const std::string& text,const std::string& location)
      :Stream(lex(text,location),location),definition(d),activity(activity){}
    std::size_t parse(int precedence=0,std::size_t nesting=1) {
        ParseActivity::Frame frame(activity,where());
        depth(nesting);std::size_t left;auto start=offset();
        if(accept("not")||accept("!"))left=node(Logic::Not,parse(30,nesting+1),0,start);
        else if(accept("(")) {left=parse(0,nesting+1);require(")");}
        else {
            auto source=take();auto found=definition.functions.find(source.text);
            if(found==definition.functions.end())fail("UNDEFINED_SOURCE","rule must reference a named function: "+source.text,where());
            auto comparison=take();
            if(comparison.text!="<"&&comparison.text!=">")fail("STRICT_RULE","rules only allow function < 0 or function > 0",where());
            auto zero=take();auto number=decimal(zero.text,where());
            if(number.lb()!=0||number.ub()!=0)fail("STRICT_RULE","strict rule comparison requires zero",where());
            left=node(comparison.text=="<"?Logic::Negative:Logic::Positive,found->second,0,source.offset);
        }
        while(true) {
            auto text=peek();int next=text=="or"||text=="||"?10:text=="and"||text=="&&"?20:-1;
            if(next<precedence)break;
            auto operation=take();auto right=parse(next+1,nesting+1);
            left=node(next==10?Logic::Or:Logic::And,left,right,operation.offset);
        }
        return left;
    }
private:
    std::size_t node(Logic op,std::size_t a,std::size_t b,std::size_t offset) {
        if(definition.nodes.size()+definition.logic.size()>=Limits::total_nodes)fail("NODE_BUDGET","definition exceeds 32768 AST nodes",location);
        RuleNode node;node.op=op;node.a=a;node.b=b;node.offset=offset;
        node.location=location+"@"+std::to_string(offset);
        if(op==Logic::Not)node.depth=definition.logic[a].depth+1;
        else if(op==Logic::And||op==Logic::Or)node.depth=std::max(definition.logic[a].depth,definition.logic[b].depth)+1;
        depth(node.depth);definition.logic.push_back(node);return definition.logic.size()-1;
    }
    Definition& definition;
    ParseActivity& activity;
};
}
void compile(Definition& definition) {
    ParseActivity activity;
    std::map<std::string,std::size_t> parameters;
    std::set<std::string> all;
    for(const auto& parameter:definition.input.parameters) {
        auto location="parameters/"+parameter.name;
        if(!name(parameter.name)||reserved(parameter.name,definition.input.coordinates))fail("SYMBOL_NAME","invalid or reserved parameter name",location);
        if(!all.insert(parameter.name).second)fail("SYMBOL_CONFLICT","duplicate mathematical name",location);
        decimal(parameter.value,location);
        Node node;node.op=Op::Number;node.token=parameter.value;node.location=location;
        parameters.emplace(parameter.name,definition.nodes.size());definition.nodes.push_back(std::move(node));
    }
    for(std::size_t i=0;i<definition.input.functions.size();++i) {
        auto id=definition.input.functions[i].id.value;
        if(!name(id)||reserved(id,definition.input.coordinates))fail("SYMBOL_NAME","invalid or reserved function name","functions/"+id);
        if(!all.insert(id).second)fail("SYMBOL_CONFLICT","parameter/function name conflict","functions/"+id);
        definition.functions.emplace(id,i);
    }
    definition.roots.resize(definition.input.functions.size());definition.records.resize(definition.roots.size());
    std::vector<int> state(definition.roots.size(),0);std::size_t chain=0;
    std::function<std::size_t(std::size_t)> build;
    build=[&](std::size_t i) {
        if(state[i]==2)return definition.roots[i];
        auto location="functions/"+definition.input.functions[i].id.value;
        if(state[i]==1)fail("EXPRESSION_CYCLE","cyclic function dependency",location);
        ParseActivity::Frame frame(activity,location);
        if(++chain>Limits::ast_depth)fail("AST_BUDGET","dependency chain exceeds 128",location);
        state[i]=1;auto& record=definition.records[i];record.source=definition.input.functions[i].id;
        record.tokens=lex(definition.input.functions[i].expression,location);
        Expression parser(definition,activity,record.tokens,location,[&](const std::string& symbol,const std::string& where) {
            auto parameter=parameters.find(symbol);if(parameter!=parameters.end())return parameter->second;
            auto function=definition.functions.find(symbol);
            if(function==definition.functions.end())fail("UNDEFINED_SYMBOL","unknown mathematical symbol: "+symbol,where);
            return build(function->second);
        },record);
        definition.roots[i]=parser.parse();parser.end();state[i]=2;--chain;return definition.roots[i];
    };
    for(std::size_t i=0;i<definition.roots.size();++i)build(i);
    for(const auto& rule:definition.input.rules) {
        RuleParser parser(definition,activity,rule.expression,"rules/"+rule.region.value);
        definition.rule_tokens.push_back(parser.tokens);
        definition.rule_roots.push_back(parser.parse());parser.end();
    }
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
