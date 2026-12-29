// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "quadratic_connectivity.hpp"
#include "quadratic_envelope.hpp"

namespace algoplasma::geometry::implicit::detail {
namespace quad {
void ensure(bool,const char*);
constexpr std::size_t volume=width*width*width;
constexpr Byte absent=255;


// Each side is an actual local fragment. The mask identifies all monotone
// patches contributing to this opening or EB, including disconnected siblings.
struct Part {Byte low,high,mask;};
struct Group {
    Byte count=0;
    std::array<Part,8> parts{};
    void add(Byte low,Byte high,Byte mask){
        ensure(count<parts.size()&&mask,"incomplete face partition");
        parts[count++]={low,high,mask};
    }
};
struct Event {
    // Low three bits index the monotone subboxes or physical corners.
    // Upper bits encode the proved simplex diagonal for an envelope.
    Byte split=0,negative_count=0,count=0;
    unsigned diagonal()const noexcept{return split>>3;}
    std::array<std::array<Byte,8>,2> owner{};
    Group interface;
    // A shared wall lives only on the negative-coordinate event if present.
    // Otherwise the positive-coordinate event owns the record.
    std::array<Group,6> walls;
};
struct Detail {
    std::array<std::int16_t,volume> codes{};
    std::vector<Event> events;
};
struct Block {
    int code=0;
    std::unique_ptr<Detail> detail;
};
struct Cell {
    int code;
    const Event* event;
    QuadraticCellView view()const{
        if(!event)return {std::size_t(code==positive),1};
        return {event->count==1?std::size_t(!event->negative_count):event->negative_count,event->count};
    }
    Byte local(unsigned sign,unsigned atom)const{
        if(!event){
            ensure(unsigned(code==positive)==sign,"wrong material at a block boundary");
            return 0;
        }
        auto result=event->owner[sign][atom];
        ensure(result<event->count,"opening without an incident volume");
        return result;
    }
};
inline std::size_t offset(const LocalIndex& p){
    return ((p[0]%width)*width+p[1]%width)*width+p[2]%width;
}
}

struct QuadraticConnectivity {
    CheckedDefinition definition;
    SourceId source;
    // Immutable coefficients of the validated original branches, once per graph.
    std::vector<quad::Quadratic> forms;
    bool envelope=false,maximum=false;
    std::array<std::optional<std::string>,3> stationary;
    LocalIndex shape{};
    std::vector<quad::Block> blocks;
    std::vector<SurfaceTag> tags;
    QuadraticConnectivity(const CheckedDefinition& d,const SourceId& s):definition(d),source(s){}
    LocalIndex origin(std::size_t i)const{
        return {i/shape[2]/shape[1]*quad::width,i/shape[2]%shape[1]*quad::width,i%shape[2]*quad::width};
    }
    const quad::Block& block(const LocalIndex& p)const{
        using namespace quad;
        return blocks[(p[0]/width*shape[1]+p[1]/width)*shape[2]+p[2]/width];
    }
    bool touches(const LocalIndex& p)const{
        const auto& b=block(p);
        return b.detail&&b.detail->codes[quad::offset(p)]>=0;
    }
    quad::Cell cell(const LocalIndex& p)const{
        using namespace quad;
        const auto& b=block(p);
        if(!b.detail)return {b.code,nullptr};
        const int c=b.detail->codes[offset(p)];
        return {c,c<0?nullptr:&b.detail->events[c]};
    }
};

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-20 01:46 +0800 | Kunpeng Zhong | create (Codex-assisted)
