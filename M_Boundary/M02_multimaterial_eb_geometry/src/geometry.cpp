// SPDX-License-Identifier: GPL-3.0-only
#include "detail.hpp"
#include <algorithm>
#include <cmath>
#include <functional>

namespace algoplasma::geometry {
namespace {
void finite(double x,const std::string& where) {if(!std::isfinite(x))fail("NONFINITE","physical numeric input/output must be finite",where);}
void finite_vector(const std::vector<double>& v) {for(auto x:v)finite(x,"physical vector");}
Exact prepared_number(const std::string& text,const std::string& location) {
    auto value=exact_number(text);
    if(!value) {auto d=value.diagnostics.front();fail(d.code,d.message,location);}
    return *value.value;
}
void canonicalize(std::vector<ActiveBranch>& branches) {
    std::sort(branches.begin(),branches.end(),[](const auto& a,const auto& b){return a.source==b.source?a.orientation<b.orientation:a.source<b.source;});
    branches.erase(std::unique(branches.begin(),branches.end(),[](const auto& a,const auto& b){return a.source==b.source&&a.orientation==b.orientation;}),branches.end());
}
std::array<double,3> cylindrical(double r,double t,double z) {
    finite(t,"theta_radians");std::array<double,3> out{r*std::cos(t),r*std::sin(t),z};for(auto x:out)finite(x,"physical output");return out;
}
}
void PreparedGeometry::Impl::point_check(const std::vector<Exact>& p) const {
    if(int(p.size())!=dimension)fail("DIMENSION","point dimension does not match geometry","point_si");
    if(definition.input().coordinates.kind==Coordinates::CylindricalRZ&&p[0]<0)fail("NEGATIVE_RADIUS","RZ radius must be nonnegative","point_si/r");
}
EvalExact PreparedGeometry::Impl::eval(const std::string& id,const std::vector<Exact>& p) const {
    auto found=source_index.find(id);if(found==source_index.end())fail("UNKNOWN_SOURCE","undeclared source",id);
    const auto& sources=definition.input().sources;
    std::vector<std::optional<EvalExact>> memo(sources.size());
    std::function<EvalExact(std::size_t)> compute=[&](std::size_t i)->EvalExact {
        if(memo[i])return *memo[i];
        const auto& s=sources[i];EvalExact out;
        if(s.operation==Operation::Affine) {
            const auto& a=affine[affine_index.at(s.id.value)];out.value=a.offset;
            for(std::size_t k=0;k<p.size();++k)out.value+=a.coefficients[k]*p[k];
            out.active={{s.id,1}};
        } else if(s.operation==Operation::Negate) {
            out=compute(source_index.at(s.operands[0].value));out.value=-out.value;
            for(auto& a:out.active)a.orientation=-a.orientation;
        } else {
            out=compute(source_index.at(s.operands[0].value));
            for(std::size_t k=1;k<s.operands.size();++k) {
                auto next=compute(source_index.at(s.operands[k].value));
                bool replace=s.operation==Operation::Minimum?next.value<out.value:next.value>out.value;
                if(replace)out=std::move(next);
                else if(next.value==out.value)out.active.insert(out.active.end(),next.active.begin(),next.active.end());
            }
        }
        canonicalize(out.active);memo[i]=out;return out;
    };
    return compute(found->second);
}
Classification PreparedGeometry::Impl::classify(const std::vector<Exact>& p) const {
    Classification out{Classification::State::Interior,std::nullopt,{},{},{}};
    std::function<void(const std::string&,std::vector<SplitUseId>)> walk=[&](const auto& id,auto path) {
        const auto& n=definition.input().partition[partition_index.at(id)];path.push_back(n.id);
        if(n.region) {out.candidates.push_back({*n.region,material_by_region.at(n.region->value)});out.candidate_paths.push_back(std::move(path));return;}
        auto e=eval(n.source->value,p);
        if(e.value==0)out.zero_splits.push_back({n.id,*n.source,e.active});
        if(e.value<=0)walk(n.negative->value,path);
        if(e.value>=0)walk(n.positive->value,std::move(path));
    };
    walk(definition.input().root.value,{});
    if(out.candidates.empty())fail("PARTITION_INTERNAL","validated tree produced no candidate","partition");
    bool uniform=true;auto material=out.candidates.front().material;
    for(const auto& c:out.candidates)uniform&=c.material==material;
    if(uniform)out.material=material;
    if(!out.zero_splits.empty())out.state=uniform?Classification::State::UniformMaterialOnZeroSet:Classification::State::BoundaryCandidates;
    return out;
}
const CheckedDefinition& PreparedGeometry::definition() const noexcept {return impl_->definition;}
Capabilities PreparedGeometry::capabilities() const noexcept {
    auto kind=definition().input().coordinates.kind;
    return {impl_->dimension,true,true,impl_->dimension==2,kind==Coordinates::Cartesian2,
            kind==Coordinates::CylindricalRZ&&definition().input().coordinates.full_circle.value(),false,false};
}
Result<Evaluation> PreparedGeometry::evaluate(const SourceId& id,const std::vector<std::string>& p) const {
    try{return ExactAccess::evaluate(*this,id,exact_point(p));}catch(const Failure& e){return bad<Evaluation>(e);}
}
Result<Classification> PreparedGeometry::classify(const std::vector<std::string>& p) const {
    try{return ExactAccess::classify(*this,exact_point(p));}catch(const Failure& e){return bad<Classification>(e);}
}
Result<NormalResult> PreparedGeometry::normal(const SourceId& id,const std::vector<std::string>& p,std::optional<double> theta) const {
    try {
        auto q=exact_point(p);impl_->point_check(q);if(theta)finite(*theta,"theta_radians");
        auto e=impl_->eval(id.value,q);if(e.value!=0)fail("NOT_ON_ZERO_SET","normal requires a point on the selected source zero set",id.value);
        NormalResult out{e.active.size()>1?NormalState::MultipleActiveBranches:NormalState::Smooth,{},e.active};
        bool rz=definition().input().coordinates.kind==Coordinates::CylindricalRZ;
        if(!rz&&theta)fail("COORDINATE_FIELDS","Cartesian normal has no theta argument",id.value);
        for(const auto& branch:e.active) {
            const auto& a=impl_->affine[impl_->affine_index.at(branch.source.value)];Exact largest=0;
            for(auto x:a.coefficients)if(CGAL::abs(x)>largest)largest=CGAL::abs(x);
            if(largest==0)continue;
            if(rz&&q[0]==0&&a.coefficients[0]!=0) {out.state=NormalState::AxisRadialIndeterminate;continue;}
            std::array<double,3> n{0,0,0};double norm=0;
            for(int k=0;k<impl_->dimension;++k) {n[k]=branch.orientation*CGAL::to_double(a.coefficients[k]/largest);finite(n[k],"normal");norm=std::hypot(norm,n[k]);}
            for(auto& x:n)x/=norm;
            if(rz) {
                if(a.coefficients[0]!=0&&!theta)fail("THETA_REQUIRED","RZ Cartesian radial normal requires the actual theta position",id.value);
                n=a.coefficients[0]==0?std::array<double,3>{0,0,n[1]}:cylindrical(n[0],*theta,n[1]);
            }
            out.cartesian_normals.push_back(n);
        }
        if(out.cartesian_normals.empty()&&out.state!=NormalState::AxisRadialIndeterminate)out.state=NormalState::NoRegularBranch;
        return good(std::move(out));
    }catch(const Failure& e){return bad<NormalResult>(e);}
}
Result<std::array<double,3>> PreparedGeometry::physical_point(const std::vector<double>& q,std::optional<double> theta) const {
    try {
        finite_vector(q);if(int(q.size())!=impl_->dimension)fail("DIMENSION","physical point dimension mismatch","physical_point");
        if(definition().input().coordinates.kind==Coordinates::CylindricalRZ) {
            if(q[0]<0)fail("NEGATIVE_RADIUS","RZ radius must be nonnegative","physical_point/r");
            if(q[0]!=0&&!theta)fail("THETA_REQUIRED","RZ Cartesian mapping requires actual theta","physical_point");
            if(theta)finite(*theta,"theta_radians");
            return good(q[0]==0?std::array<double,3>{0,0,q[1]}:cylindrical(q[0],*theta,q[1]));
        }
        if(theta)fail("COORDINATE_FIELDS","Cartesian mapping has no theta argument","physical_point");
        return good(std::array<double,3>{q[0],q[1],impl_->dimension==3?q[2]:0});
    }catch(const Failure& e){return bad<std::array<double,3>>(e);}
}
Result<std::array<double,3>> PreparedGeometry::physical_gradient(const std::vector<double>& q,const std::vector<double>& gradient,std::optional<double> theta) const {
    try {
        finite_vector(q);finite_vector(gradient);if(theta)finite(*theta,"theta_radians");
        if(int(q.size())!=impl_->dimension)fail("DIMENSION","gradient location dimension mismatch","physical_gradient");
        if(definition().input().coordinates.kind!=Coordinates::CylindricalRZ) {
            if(int(gradient.size())!=impl_->dimension)fail("DIMENSION","Cartesian gradient dimension mismatch","physical_gradient");
            if(theta)fail("COORDINATE_FIELDS","Cartesian gradient has no theta argument","physical_gradient");
            return good(std::array<double,3>{gradient[0],gradient[1],impl_->dimension==3?gradient[2]:0});
        }
        if(gradient.size()!=3)fail("DIMENSION","RZ metric gradient input order is dr,dtheta,dz","physical_gradient");
        if(q[0]<0)fail("NEGATIVE_RADIUS","RZ radius must be nonnegative","physical_gradient");
        if(q[0]==0) {
            if(gradient[0]!=0||gradient[1]!=0)fail("AXIS_LIMIT_REQUIRED","axis transverse gradient needs a separately supplied physical regular limit","physical_gradient");
            return good(std::array<double,3>{0,0,gradient[2]});
        }
        if(!theta&&(gradient[0]!=0||gradient[1]!=0))fail("THETA_REQUIRED","physical transverse gradient requires actual theta","physical_gradient");
        if(theta)finite(*theta,"theta_radians");
        if(gradient[0]==0&&gradient[1]==0)return good(std::array<double,3>{0,0,gradient[2]});
        double t=*theta;double tangential=gradient[1]/q[0];finite(tangential,"physical_gradient/theta");
        std::array<double,3> out{gradient[0]*std::cos(t)-tangential*std::sin(t),gradient[0]*std::sin(t)+tangential*std::cos(t),gradient[2]};
        for(auto x:out)finite(x,"physical_gradient output");
        return good(out);
    }catch(const Failure& e){return bad<std::array<double,3>>(e);}
}
Result<NormalResult> PreparedGeometry::grid_face_normal(FaceAxis axis,double radius,std::optional<double> theta) const {
    try {
        finite(radius,"grid_face_normal/radius");if(theta)finite(*theta,"theta_radians");
        if(radius<0)fail("NEGATIVE_RADIUS","radius must be nonnegative","grid_face_normal");
        NormalResult out{NormalState::Smooth,{}, {}};
        if(definition().input().coordinates.kind==Coordinates::CylindricalRZ) {
            if(axis==FaceAxis::Z)out.cartesian_normals.push_back({0,0,1});
            else if(axis==FaceAxis::R||axis==FaceAxis::Theta) {
                if(radius==0){out.state=NormalState::AxisRadialIndeterminate;return good(out);}
                if(!theta)fail("THETA_REQUIRED","RZ grid face direction requires the actual theta","grid_face_normal");
                if(axis==FaceAxis::R)out.cartesian_normals.push_back({std::cos(*theta),std::sin(*theta),0});
                else out.cartesian_normals.push_back({-std::sin(*theta),std::cos(*theta),0});
            } else fail("FACE_AXIS","RZ grid face axis is R, Theta or Z","grid_face_normal");
        } else {
            if(theta)fail("COORDINATE_FIELDS","Cartesian face has no theta argument","grid_face_normal");
            if(axis==FaceAxis::X)out.cartesian_normals.push_back({1,0,0});
            else if(axis==FaceAxis::Y)out.cartesian_normals.push_back({0,1,0});
            else if(axis==FaceAxis::Z&&impl_->dimension==3)out.cartesian_normals.push_back({0,0,1});
            else fail("FACE_AXIS","axis is not present in these Cartesian coordinates","grid_face_normal");
        }
        return good(out);
    }catch(const Failure& e){return bad<NormalResult>(e);}
}
Result<MetricResult> PreparedGeometry::metric(double r) const {
    try {
        finite(r,"radius_si");if(r<0)fail("NEGATIVE_RADIUS","radius must be nonnegative","metric");
        if(definition().input().coordinates.kind==Coordinates::CylindricalRZ)return good(MetricResult{r,r,1,r});
        return good(MetricResult{1,1,1,1});
    }catch(const Failure& e){return bad<MetricResult>(e);}
}
double PreparedGeometry::theta_start_radians() const noexcept {return impl_->theta_start;}
double PreparedGeometry::theta_width_radians() const noexcept {return impl_->theta_width;}
Result<PreparedGeometry> PreparedGeometry::independent_context() const {return prepare(definition());}
Result<PreparedGeometry> prepare(const CheckedDefinition& d) {
    try {
        auto p=std::make_shared<PreparedGeometry::Impl>(d);const auto& in=d.input();
        p->dimension=in.coordinates.kind==Coordinates::Cartesian3?3:2;
        if(in.coordinates.kind==Coordinates::CylindricalRZ) {
            double factor=in.coordinates.angle_unit=="deg"?std::acos(-1.)/180.:1.;
            p->theta_start=CGAL::to_double(prepared_number(in.coordinates.theta_start,"coordinates/theta_start"))*factor;
            p->theta_width=in.coordinates.full_circle.value()?2*std::acos(-1.):CGAL::to_double(prepared_number(in.coordinates.theta_width,"coordinates/theta_width"))*factor;
        }
        for(std::size_t i=0;i<in.sources.size();++i) {
            const auto& s=in.sources[i];p->source_index[s.id.value]=i;
            if(s.operation==Operation::Affine) {
                AffineSupport a{s.id,{},prepared_number(s.offset,s.id.value+"/b")};
                for(const auto& x:s.coefficients)a.coefficients.push_back(prepared_number(x,s.id.value+"/a"));
                p->affine_index[s.id.value]=p->affine.size();p->affine.push_back(std::move(a));
            }
        }
        for(std::size_t i=0;i<in.partition.size();++i)p->partition_index[in.partition[i].id.value]=i;
        for(const auto& v:in.regions)p->material_by_region[v.id.value]=v.material;
        std::function<std::set<std::string>(const std::string&)> descend=[&](const auto& id) {
            const auto& n=in.partition[p->partition_index.at(id)];std::set<std::string> out;
            if(n.region)out.insert(n.region->value);
            else for(auto child:{*n.negative,*n.positive}) {auto set=descend(child.value);out.insert(set.begin(),set.end());}
            p->descendant_regions[id]=out;return out;
        };
        descend(in.root.value);return good(PreparedGeometry(std::move(p)));
    }catch(const Failure& e){return bad<PreparedGeometry>(e);}
}
Result<PreparedGeometry> prepare_geometry(DefinitionInput d) {
    auto checked=normalize_validate(std::move(d));if(!checked)return {std::nullopt,std::move(checked.diagnostics)};return prepare(*checked.value);
}
Result<PreparedGeometry> load_geometry_file(const std::string& path) {
    auto parsed=read_json_file(path);if(!parsed)return {std::nullopt,std::move(parsed.diagnostics)};
    auto out=prepare_geometry(std::move(*parsed.value));for(auto& e:out.diagnostics)e.location=path+":"+e.location;return out;
}
} // namespace algoplasma::geometry

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
