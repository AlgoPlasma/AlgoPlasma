// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "planar_support_detail.hpp"
#include <algoplasma/geometry/planar_product.hpp>
#include "stratified_selection_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct ProductData {
    CheckedDefinition definition;
    ProductRequest request;
    LineCompleteness completeness=LineCompleteness::Partial;
    std::vector<PlaneEntry> planes;
    std::vector<PlaneAnalysis> analyses;
    std::array<ProductAxis,2> axes;
    std::vector<StratifiedCell> strata;
    std::vector<ProductCellSupport> supports;
    std::vector<ProductZeroLayer> zero;
    ProductConsumption used;
    std::vector<Diagnostic> diagnostics;
};
struct ProductAccess {
    static ProductPartition product(std::shared_ptr<const ProductData> p){return ProductPartition(std::move(p));}
    static std::shared_ptr<const ProductData> owned(const ProductPartition& p){return p.data_;}
};
PlaneAnalysis analyze_product(const CheckedDefinition&,const ProductRequest&,const PlaneTraceSpec&,AnalysisWork&,std::size_t& witness_attempts);
std::string plane_identity(const CheckedDefinition&,const ProductRequest&,const PlaneTraceSpec&);
ProductPointQuery product_query(const ProductData&,const std::array<std::string,2>&,AnalysisWork&);
Result<ProductPartition> product_with_work(const CheckedDefinition&,ProductRequest,AnalysisWork&);
Result<ProductSelection> select_with_work(const ProductPartition&,StrictSelector,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
