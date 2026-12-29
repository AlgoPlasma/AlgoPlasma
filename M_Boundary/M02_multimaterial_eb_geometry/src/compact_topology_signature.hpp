// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace algoplasma::geometry::implicit::detail {
// A v1 graph begins with a decimal field length. The distinct tag, block size,
// match policy, token grammar and unpadded base64url alphabet are part of v2.
// References never cross a 32 KiB decoded block. The hash selects a candidate
// only: every byte of every match is checked against the original input.
class CompactTopologySignature {
    static constexpr std::size_t block_size=32768;
    static constexpr std::size_t slots=16384;
    static constexpr std::string_view alphabet=
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::array<unsigned char,block_size> data_;
    std::array<std::uint16_t,slots> positions_;
    std::size_t used_=0;
    unsigned bits_=0,pending_=0;
    std::string& out_;
    const std::size_t limit_;

    bool digit(unsigned value){
        if(out_.size()>=limit_)return false;
        out_.push_back(alphabet[value&63u]);
        return true;
    }
    bool byte(unsigned value){
        pending_=(pending_<<8)|value;bits_+=8;
        while(bits_>=6){
            bits_-=6;
            if(!digit(pending_>>bits_))return false;
        }
        return true;
    }
    // 0..127 encode 1..128 literal bytes. 128..255 encode a match of
    // 4..131 bytes followed by its nonzero big-endian 16-bit back distance.
    bool literals(std::size_t start,std::size_t end){
        while(start<end){
            const auto length=std::min<std::size_t>(128,end-start);
            if(!byte(static_cast<unsigned>(length-1)))return false;
            for(std::size_t i=0;i<length;++i)if(!byte(data_[start++]))return false;
        }
        return true;
    }
    bool block(){
        positions_.fill(0);
        std::size_t start=0,pos=0;
        while(pos+4<=used_){
            std::uint32_t key=0;
            for(unsigned k=0;k<4;++k)key=(key<<8)|data_[pos+k];
            const auto hash=static_cast<std::uint32_t>(key*2654435761u)>>18;
            const auto last=positions_[hash];
            positions_[hash]=static_cast<std::uint16_t>(pos+1);
            if(!last){++pos;continue;}
            const std::size_t previous=last-1;
            std::size_t length=0;
            const auto end=std::min<std::size_t>(131,used_-pos);
            while(length<end&&data_[previous+length]==data_[pos+length])++length;
            if(length<4){++pos;continue;}
            // Overlap is legal: decoding copies one byte at a time.
            const auto distance=static_cast<unsigned>(pos-previous);
            if(!literals(start,pos)||!byte(128u+static_cast<unsigned>(length-4))||
               !byte(distance>>8)||!byte(distance&255u))return false;
            pos+=length;start=pos;
        }
        if(!literals(start,used_))return false;
        used_=0;
        return true;
    }
public:
    static constexpr std::string_view version="!APGT2!";
    static constexpr std::size_t legacy_limit=16777216;
    CompactTopologySignature(std::string& out,std::size_t limit):out_(out),limit_(limit){}
    bool begin(){
        if(!out_.empty()||version.size()>limit_)return false;
        out_.append(version);return true;
    }
    bool write(std::string_view text){
        while(!text.empty()){
            const auto n=std::min(text.size(),block_size-used_);
            std::copy_n(text.data(),n,data_.data()+used_);
            text.remove_prefix(n);used_+=n;
            if(used_==block_size&&!block())return false;
        }
        return true;
    }
    bool finish(){
        if(used_&&!block())return false;
        return bits_==0||digit(pending_<<(6-bits_));
    }
};
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-14 12:18 +0800 | Kunpeng Zhong | create (Codex-assisted)
