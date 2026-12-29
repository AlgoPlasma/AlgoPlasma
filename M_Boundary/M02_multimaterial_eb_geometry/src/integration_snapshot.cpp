// SPDX-License-Identifier: GPL-3.0-only
#include "integration_planar.hpp"
#include "integration_snapshot_caps.hpp"
#include "quadratic_domain.hpp"
#include "integration_section_height.hpp"
#include "area_support_detail.hpp"
#include "oblique_affine_support.hpp"
#include <map>
#include <sstream>

namespace algoplasma::geometry::implicit::detail::integration {
Surface bounded_quadratic(const QuadraticPatch&);
namespace {
Vec vector_of(const std::array<std::string,3>& coordinates)
{
    return {number(coordinates[0]),number(coordinates[1]),number(coordinates[2])};
}

Vec grid_ray(const ImplicitFaceDirection& direction)
{
    if (!direction.axis || *direction.axis<0 || *direction.axis>=3)
        throw MissingSupport("Cartesian face lacks its reference axis");
    Vec ray{};
    ray[*direction.axis]=1;
    return ray;
}

template<class Piece,class Direction>
Vec piece_ray(const Piece& piece,const Direction& reference)
{
    // A merged planar piece may have several coincident source witnesses.
    // Each binding already maps its original positive ray to the formal face.
    for (const auto& binding : reference.bindings()) {
        if (binding.piece!=piece.ordinal()) continue;
        const auto& rays=piece.source_facts().at(binding.source).record().positive_ray_keys;
        if (rays.size()!=1) continue;
        auto ray=vector_of(rays.front());
        for (auto& component : ray) component*=binding.source_to_face_sign;
        return ray;
    }
    throw MissingSupport("Cartesian planar piece lacks an oriented source ray");
}

template<class Domain>
void add_domain(Surface& out,const Domain& domain,Vec ray)
{
    // A cycle belongs to one original chart. Its vertex IDs cannot be
    // interpreted in a neighboring chart, even within a merged formal face.
    if (domain.outer_cycles.empty())
        throw MissingSupport("Cartesian chart has no outer boundary");
    std::map<std::size_t,RecordedPoint> vertices;
    for (const auto& vertex : domain.boundary_vertices)
        vertices.emplace(vertex.first,vertex.second.values);

    auto add_loop=[&](const PiecewiseProofCycle& cycle,int weight) {
        std::vector<RecordedPoint> ring;
        ring.reserve(cycle.vertices.size());
        for (auto id : cycle.vertices) ring.push_back(vertices.at(id));
        recorded_polygon(out,ring,ray,weight);
    };
    for (const auto& cycle : domain.outer_cycles) add_loop(cycle,1);
    for (const auto& cycle : domain.inner_cycles) add_loop(cycle,-1);
}

template<class Support,class Direction>
void add_pieces(Surface& out,const Support& support,const std::optional<Direction>& reference,
                const ImplicitFaceDirection& direction)
{
    if (support.pieces().empty() || (direction.kind!=ImplicitDirectionKind::GridAxis && !reference))
        throw MissingSupport("Cartesian face lacks finite pieces or a direction binding");
    for (const auto& piece : support.pieces()) {
        const Vec ray=direction.kind==ImplicitDirectionKind::GridAxis
            ? grid_ray(direction) : piece_ray(piece,*reference);
        if constexpr (std::is_same_v<Support,PiecewiseFaceSupportRef>) {
            if (piece.proof_domains().empty())
                throw MissingSupport("Piecewise face lacks its planar domains");
            for (const auto& domain : piece.proof_domains()) add_domain(out,domain,ray);
        } else {
            add_domain(out,piece.proof_domain(),ray);
        }
    }
}

Surface box_wall(const FaceChart& chart,int sign)
{
    RecordedPoint low{}, high{};
    low[chart.normal_axis]=high[chart.normal_axis]=chart.fixed;
    for (int i=0;i<2;++i) {
        low[chart.axes[i]]=chart.lower[i];
        high[chart.axes[i]]=chart.upper[i];
    }
    return recorded_rectangle(low,high,chart.normal_axis,sign);
}

// A one-dimensional clipping endpoint can only be reused if its published
// enclosure is an exact point. Never refine it by invoking RootSupport.
std::string endpoint(const ProductData& product,int axis,EndpointRef ref)
{
    if (ref.kind==EndpointKind::RequestLower) return product.request.lower[axis];
    if (ref.kind==EndpointKind::RequestUpper) return product.request.upper[axis];
    const auto& event=product.axes[axis].overlay->roots().at(ref.root);
    for (const auto& trace : event.roots) {
        const auto& location=trace.root.location;
        if (location.lower==location.upper) return location.lower;
    }
    throw MissingSupport("Product patch lacks exact finite clipping endpoints");
}

void add_patch(Surface& out,const FacePatchSupport& patch)
{
    const auto& chart=patch.chart();
    const auto& area=patch.area();
    if (area.backend()==AreaBackend::Ordinary) {
        for (const auto& edge : area.boundary())
            if (edge.kind()==AreaBoundaryKind::OrdinaryCurve)
                throw MissingSupport("Ordinary grid patch lacks an explicit trim curve");
        auto full=box_wall(chart,1);
        out.charts.push_back(std::move(full.charts.front()));
        return;
    }
    const auto& owner=AreaAccess::owned(area)->owner;
    const auto* selected=std::get_if<std::shared_ptr<const SelectionData>>(&owner);
    if(!selected||!*selected)throw MissingSupport("Grid patch has no finite selected strata");
    const auto& selection=**selected;
    for (auto id : selection.components.at(area.component()).strata) {
        if (auto base=std::get_if<std::shared_ptr<const ProductData>>(&selection.base)) {
            const auto& data=**base;
            if (data.strata.at(id).dimension!=2) continue;
            const auto& parts=data.supports.at(id).axis_parts;
            RecordedPoint low{},high{};
            low[chart.normal_axis]=high[chart.normal_axis]=chart.fixed;
            for (int k=0;k<2;++k) {
                const auto& part=data.axes[k].parts.at(parts[k]);
                const int a=data.request.axes[k];
                low[a]=endpoint(data,k,part.lower);
                high[a]=endpoint(data,k,part.upper);
            }
            auto box=recorded_rectangle(low,high,chart.normal_axis);
            out.charts.push_back(std::move(box.charts.front()));
        } else if (auto base=std::get_if<std::shared_ptr<const AffineData>>(&selection.base)) {
            const auto& data=**base;
            if (data.strata.at(id).dimension!=2) continue;
            std::vector<RecordedPoint> ring;
            for (const auto& vertex : data.supports.at(id).vertices) {
                RecordedPoint p{};
                p[chart.normal_axis]=chart.fixed;
                for (int k=0;k<2;++k) p[data.request.axes[k]]=vertex.coordinates[k];
                ring.push_back(p);
            }
            Vec ray{};
            ray[chart.normal_axis]=1;
            recorded_polygon(out,ring,ray);
        } else {
            throw MissingSupport("Algebraic grid patch lacks an exported bounded chart");
        }
    }
    if (out.charts.empty()) throw MissingSupport("Grid patch lacks finite area strata");
}

std::string spelling(const SupportQ& q)
{
    std::ostringstream text;
    text<<q;
    return text.str();
}

void add_oblique(Surface& out,const ObliqueRing& ring,const ImplicitFaceDirection& direction)
{
    if (ring.vertices.empty()) throw MissingSupport("Oblique support lacks its vertex ring");
    std::vector<RecordedPoint> points;
    for (const auto& use : ring.vertices) {
        const auto& p=use.geometry->oblique->endpoints[0];
        points.push_back({spelling(p[0]),spelling(p[1]),spelling(p[2])});
    }
    Vec ray{};
    if (direction.kind==ImplicitDirectionKind::GridAxis) {
        ray=grid_ray(direction);
    } else {
        const auto& plane=*ring.vertices.front().geometry->oblique->plane;
        if (!direction.source || *direction.source!=plane.source)
            throw MissingSupport("Oblique support lacks its original plane direction");
        for (int a=0;a<3;++a) ray[a]=number(spelling(plane.coefficients[a]));
    }
    recorded_polygon(out,points,ray);
}
} // namespace

Surface cartesian_surface(const GeometricFaceRef& geometry,const ImplicitFaceDirection& direction)
{
    if(const auto* ring=oblique_internal::ring(geometry.finite_support())){
        Surface out;
        add_oblique(out,*ring,direction);
        return out;
    }
    if(auto patch=quadratic_patch(geometry)){
        if((patch->axis==3&&!direction.source)||
           (patch->axis<3&&(!direction.axis||*direction.axis!=patch->axis)))
            throw MissingSupport("quadratic support lacks a matching physical direction");
        return bounded_quadratic(*patch);
    }
    const height::Atlas* profile=nullptr;
    if(const auto* row=height::binding(geometry,profile)){
        if(row->axis==3?(!direction.source||*direction.source!=profile->source):direction.axis!=row->axis)
            throw MissingSupport("height chart has no matching physical direction");
        return height_surface(*profile,row->cell,row->axis,row->local);
    }
    Surface out;
    if (auto piecewise=geometry.piecewise_support())
        add_pieces(out,*piecewise,direction.piecewise,direction);
    else if (auto shared=geometry.shared_support())
        add_pieces(out,*shared,direction.shared,direction);
    else if (const auto* patch=geometry.grid_patch())
        add_patch(out,*patch);
    else if (const auto* zero=geometry.whole_zero()) {
        for (const auto& derivative : zero->normal_derivatives()) {
            if (derivative && (derivative->lower>0 || derivative->upper<0))
                return box_wall(zero->chart(),derivative->lower>0?1:-1);
        }
        throw MissingSupport("Whole-zero face lacks a strict normal derivative bound");
    }
    else
        return mother_surface(geometry,direction);
    return out;
}
} // namespace algoplasma::geometry::implicit::detail::integration

// 2026-12-27 14:10 +0800 | Kunpeng Zhong | create (Codex-assisted)
