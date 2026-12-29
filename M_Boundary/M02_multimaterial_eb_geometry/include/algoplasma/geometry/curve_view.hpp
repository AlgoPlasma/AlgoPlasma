// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/boundary_complex.hpp>
#include <algoplasma/geometry/curve_view_fwd.hpp>
namespace algoplasma::geometry::implicit {
namespace detail {struct CurveViewData;struct CurveViewAccess;}
enum class CurveViewCapability {Complete,Unavailable,Unresolved};
struct CurveViewEndOccurrence {
    std::size_t chart=0;
    ChartEnd end=ChartEnd::Lower;
};
/// An actual exact chart endpoint. No decimal approximation or grid carrier
/// is required to locate it. Its lifetime is independent of its parent handles.
class CurveEndpointView {
public:
    const std::optional<std::string>& rational_parameter()const noexcept;
    Result<BoundaryPosition> locate(const std::string& maximum_width,const AnalysisBudget& = {})const;
    bool same_owner(const CurveEndpointView&)const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
private:
    std::shared_ptr<const detail::CurveViewData> owner_;
    std::size_t chart_;ChartEnd end_;
    CurveEndpointView(std::shared_ptr<const detail::CurveViewData> p,std::size_t c,ChartEnd e)
        :owner_(std::move(p)),chart_(c),end_(e){}
    friend struct detail::CurveViewAccess;
};
/// One exact physical-coordinate chart, ordered within an owning whole curve.
/// Lower/Upper refer to increasing parameter, independently of direction().
class CurveChartView {
public:
    Coordinates coordinates()const noexcept;
    int parameter_axis()const noexcept;
    int direction()const noexcept;
    std::array<CurveEndpointView,2> domain()const;
    std::size_t backing_piece_count()const noexcept;
    bool same_owner(const CurveChartView&)const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
    /// Portable input is a finite-decimal token. Locate irrational domain
    /// limits directly through locate_end(); they are never rounded to tokens.
    Result<CurveChartLocation> query(const std::string& physical_parameter,
        const std::string& maximum_width,const AnalysisBudget& = {})const;
    Result<CurveChartLocation> locate_end(ChartEnd,const std::string& maximum_width,
        const AnalysisBudget& = {})const;
private:
    std::shared_ptr<const detail::CurveViewData> owner_;
    std::size_t index_;
    CurveChartView(std::shared_ptr<const detail::CurveViewData> p,std::size_t i):owner_(std::move(p)),index_(i){}
    friend struct detail::CurveViewAccess;
};
/// Complete geometric traversal plus every original backing occurrence.
/// Construct once under an explicit budget and retain the view for queries.
/// Old backend chart indices and new view-local indices are distinct domains.
class CurveView {
public:
    const std::string& key()const noexcept;
    CurveViewCapability capability()const noexcept;
    std::optional<CurveTopology> topology()const noexcept;
    std::size_t chart_count()const noexcept;
    CurveChartView chart(std::size_t)const;
    const std::optional<std::array<CurveViewEndOccurrence,2>>& end_occurrences()const noexcept;
    const AnalysisConsumption& consumption()const noexcept;
    const std::vector<Diagnostic>& diagnostics()const noexcept;
    bool same_owner(const CurveView&)const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
    /// Finite-decimal physical parameter; direct exact endpoint location below.
    Result<BoundaryCurveLocation> query(const CurveChartView&,const std::string& physical_parameter,
        const std::string& maximum_width,const AnalysisBudget& = {})const;
    Result<BoundaryCurveLocation> locate_chart_end(const CurveChartView&,ChartEnd,
        const std::string& maximum_width,const AnalysisBudget& = {})const;
private:
    std::shared_ptr<const detail::CurveViewData> owner_;
    explicit CurveView(std::shared_ptr<const detail::CurveViewData> p):owner_(std::move(p)){}
    friend struct detail::CurveViewAccess;
};
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
