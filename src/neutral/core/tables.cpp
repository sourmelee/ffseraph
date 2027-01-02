#include "tables.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <utility>

namespace seraph::neutral {
namespace {
constexpr char damaged[]="The module's tables are damaged";
[[noreturn]] void refuse(const std::string& why){throw std::runtime_error(std::string(damaged)+" ("+why+").");}
void need(bool ok,const char* why){if(!ok)refuse(why);}

struct Reader {
    const std::vector<std::uint8_t>& b;
    std::uint64_t textsAt=0,textsSize=0;
    std::vector<std::pair<std::uint64_t,std::uint64_t>> taken;

    std::uint32_t u16(std::uint64_t at) const {return std::uint32_t(b[at])|std::uint32_t(b[at+1])<<8;}
    std::uint32_t u32(std::uint64_t at) const {return u16(at)|u16(at+2)<<16;}
    // A part: `count` bytes at a multiple of 4, before the texts, filled up
    // to the next multiple of 4 with zeros. Every part is noted, so that the
    // end can tell whether each byte belongs to exactly one.
    std::uint64_t part(std::uint64_t at,std::uint64_t count){
        need(at%4==0&&at<=textsAt&&count<=textsAt-at,"a part lies outside the file");
        const auto end=at+count+(4-count%4)%4;
        need(end<=textsAt,"a part lies outside the file");
        for(auto i=at+count;i<end;++i)need(b[i]==0,"what fills a part up is not zero");
        taken.emplace_back(at,end);
        return at;
    }
    std::string text(std::uint64_t at) const {
        need(at<textsSize,"a text lies outside the texts");
        const auto* begin=b.data()+textsAt+at;
        // The texts end with a zero, so a text always ends inside them.
        const auto length=std::strlen(reinterpret_cast<const char*>(begin));
        std::string out(reinterpret_cast<const char*>(begin),length);
        // UTF-8, as the writer wrote it: no stray or cut-off bytes.
        for(std::size_t i=0;i<out.size();){
            const auto c=static_cast<unsigned char>(out[i]);
            const std::size_t more=c<0x80?0:c>=0xC2&&c<0xE0?1:c>=0xE0&&c<0xF0?2:c>=0xF0&&c<0xF5?3:4;
            need(more<4&&more<out.size()-i,"a text is not UTF-8");
            for(std::size_t k=1;k<=more;++k)need((static_cast<unsigned char>(out[i+k])&0xC0)==0x80,"a text is not UTF-8");
            if(more>=2){ // no overlong forms, no surrogates, nothing past U+10FFFF
                const auto second=static_cast<unsigned char>(out[i+1]);
                need(!(c==0xE0&&second<0xA0)&&!(c==0xED&&second>=0xA0)&&!(c==0xF0&&second<0x90)&&!(c==0xF4&&second>=0x90),"a text is not UTF-8");
            }
            i+=more+1;
        }
        return out;
    }
};
int width(ColumnKind kind){
    switch(kind){
    case ColumnKind::u8:case ColumnKind::i8:return 1;
    case ColumnKind::u16:case ColumnKind::i16:case ColumnKind::ref:return 2;
    case ColumnKind::u32:case ColumnKind::i32:return 4;
    default:return 0;
    }
}
// `count` numbers or refs of one kind.
std::vector<std::int64_t> numbers(Reader& r,ColumnKind kind,std::uint64_t at,std::uint64_t count){
    const auto wide=std::uint64_t(width(kind));
    need(wide!=0,"unknown kind of column");
    at=r.part(at,wide*count);
    std::vector<std::int64_t> out;out.reserve(std::size_t(count));
    for(std::uint64_t i=0;i<count;++i){
        const auto p=at+i*wide;
        switch(kind){
        case ColumnKind::u8:out.push_back(r.b[p]);break;
        case ColumnKind::i8:out.push_back(std::int8_t(r.b[p]));break;
        case ColumnKind::u16:out.push_back(r.u16(p));break;
        case ColumnKind::i16:out.push_back(std::int16_t(r.u16(p)));break;
        case ColumnKind::u32:out.push_back(r.u32(p));break;
        case ColumnKind::i32:out.push_back(std::int32_t(r.u32(p)));break;
        default:{const auto v=r.u16(p);out.push_back(v==0xFFFF?noRow:std::int64_t(v));}
        }
    }
    return out;
}
}

const char* columnKindName(ColumnKind kind){
    static constexpr const char* names[]{"u8","i8","u16","i16","u32","i32","text","ref","list"};
    return names[std::size_t(kind)];
}
std::int64_t Column::listValue(std::size_t row,std::size_t index) const {
    if(index>=listSize(row))throw std::out_of_range("list index");
    return numbers.at(starts[row]+index);
}
const Column* Table::find(std::string_view column) const {
    for(const auto& c:columns)if(c.name==column)return &c;
    return nullptr;
}
const Column& Table::column(std::string_view column,ColumnKind kind) const {
    const auto* found=find(column);
    if(!found)throw std::runtime_error("The module's table \""+name+"\" has no column \""+std::string(column)+"\".");
    if(found->kind!=kind)
        throw std::runtime_error("The column \""+std::string(column)+"\" of the module's table \""+name+"\" holds "+
            columnKindName(found->kind)+", not "+columnKindName(kind)+".");
    return *found;
}
Tables::Tables(std::vector<Table> tables):tables_(std::move(tables)) {
    // A ref names its table by its place, so the places move with the tables.
    std::vector<std::string> named;
    for(const auto& t:tables_)named.push_back(t.name);
    std::sort(tables_.begin(),tables_.end(),[](const Table& a,const Table& b){return a.name<b.name;});
    for(auto& t:tables_)for(auto& c:t.columns)if(c.target>=0)c.target=int(find(named.at(std::size_t(c.target)))-tables_.data());
}
const Table* Tables::find(std::string_view table) const {
    // In the order of their names, as the file has them.
    const auto at=std::lower_bound(tables_.begin(),tables_.end(),table,[](const Table& t,std::string_view name){return t.name<name;});
    return at!=tables_.end()&&at->name==table?&*at:nullptr;
}
const Table& Tables::table(std::string_view table) const {
    if(const auto* found=find(table))return *found;
    throw std::runtime_error("The module has no table \""+std::string(table)+"\".");
}

Tables Tables::read(const std::vector<std::uint8_t>& b){
    need(b.size()>=24&&std::memcmp(b.data(),"FFMD",4)==0,"these are not packed tables of a module");
    Reader r{b};
    const auto version=r.u16(4),zero=r.u16(6);
    need(version==1&&zero==0,"this version is not read here");
    const std::uint64_t size=r.u32(8),many=r.u32(12);
    r.textsAt=r.u32(16);r.textsSize=r.u32(20);
    need(size==b.size()&&r.textsAt+r.textsSize==size&&r.textsAt%4==0&&r.textsAt>=24,"the sizes in the header do not fit the file");
    need(r.textsSize>=4&&b[std::size_t(r.textsAt)]==0&&b[std::size_t(size-1)]==0,"the texts must begin with the empty text and end with a zero");
    r.taken.emplace_back(0,24);r.taken.emplace_back(r.textsAt,size);
    need(many<=(r.textsAt-24)/16,"more tables than the file holds");
    r.part(24,16*many);

    Tables out;out.tables_.resize(std::size_t(many));
    std::vector<std::pair<std::uint64_t,std::uint64_t>> lists; // of each table: number of columns, where they are listed
    lists.resize(std::size_t(many));
    for(std::uint64_t k=0;k<many;++k){
        const auto at=24+16*k;
        auto& t=out.tables_[std::size_t(k)];
        t.name=r.text(r.u32(at));
        const std::uint64_t columns=r.u32(at+4);
        t.rows=r.u32(at+8);
        need(columns<=r.textsAt/20,"more columns than the file holds");
        lists[std::size_t(k)]={columns,r.part(r.u32(at+12),20*columns)};
        need(k==0||out.tables_[std::size_t(k-1)].name<t.name,"the tables are not in order, or one is there twice");
    }
    for(std::size_t k=0;k<out.tables_.size();++k){
        auto& t=out.tables_[k];
        const auto rows=std::uint64_t(t.rows);
        for(std::uint64_t c=0;c<lists[k].first;++c){
            const auto at=lists[k].second+20*c;
            Column column;
            const auto kind=b[std::size_t(at+4)],element=b[std::size_t(at+5)];
            need(kind<=std::uint8_t(ColumnKind::list)&&element<=std::uint8_t(ColumnKind::list),"unknown kind of column");
            column.kind=ColumnKind(kind);
            if(column.kind==ColumnKind::list){
                column.element=ColumnKind(element);
                need(width(column.element)!=0,"a list holds numbers or refs");
            }else need(element==0,"a column that is no list names a kind of elements");
            const auto target=r.u16(at+6);
            const bool leads=column.kind==ColumnKind::ref||(column.kind==ColumnKind::list&&column.element==ColumnKind::ref);
            if(leads){need(target<many,"a ref leads to no table");column.target=int(target);}
            else need(target==0xFFFF,"a column that is no ref names a table");
            const std::uint64_t first=r.u32(at+8),second=r.u32(at+12),count=r.u32(at+16);
            if(column.kind==ColumnKind::text){
                need(count==rows&&second==0,"a column of texts has another length");
                const auto values=r.part(first,4*rows);
                column.texts.reserve(std::size_t(rows));
                for(std::uint64_t i=0;i<rows;++i)column.texts.push_back(r.text(r.u32(values+4*i)));
            }else if(column.kind==ColumnKind::list){
                const auto starts=r.part(first,4*rows+4);
                column.starts.reserve(std::size_t(rows)+1);
                for(std::uint64_t i=0;i<=rows;++i)column.starts.push_back(r.u32(starts+4*i));
                need(column.starts.front()==0&&column.starts.back()==count&&std::is_sorted(column.starts.begin(),column.starts.end()),
                    "the starts of a column of lists are out of order");
                column.numbers=numbers(r,column.element,second,count);
            }else{
                need(count==rows&&second==0,"a column has another length");
                column.numbers=numbers(r,column.kind,first,rows);
            }
            column.name=r.text(r.u32(at));
            need(t.find(column.name)==nullptr,"a column is there twice");
            t.columns.push_back(std::move(column));
        }
    }
    // A ref names a row that is there.
    for(const auto& t:out.tables_)for(const auto& c:t.columns)if(c.target>=0){
        const auto rows=std::int64_t(out.tables_[std::size_t(c.target)].rows);
        for(const auto v:c.numbers)need(v==noRow||v<rows,"a ref names a row that is not there");
    }
    // Every byte belongs to exactly one part.
    std::sort(r.taken.begin(),r.taken.end());
    std::uint64_t end=0;
    for(const auto& [from,to]:r.taken){
        need(from>=end,"two parts share a byte");
        need(from==end,"bytes belong to no part");
        end=to;
    }
    need(end==size,"bytes after the last part");
    return out;
}
}
