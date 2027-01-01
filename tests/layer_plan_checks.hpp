#pragma once
#include "../host/layer_plan.hpp"

static void testLayerPlan() {
    using gpu::Interval;
    using gpu::LayerPlan;
    using gpu::Pass;
    LayerPlan plan;
    const QSizeF size(1000,620);
    const Op fill{1,0xff394956,0,0,1000,620};
    const Op circle{2,0xff10171e,20,25,56,56};
    const Op minus{3,0xffedf4fc,38,53,58,53,2};
    const Op plus{3,0xffedf4fc,48,43,48,63,2};
    const Op path{7,0,20,20,25,20,30,25,30,30};
    const Op curve{8,0,0,0,25,30,20,25,20,20};
    const Op end{9,0xffcfdae4};
    std::vector<Op> ops;
    auto build=[&](double scale=1.,const int32_t* spans=nullptr,int count=0) {
        return plan.build(ops.data(),int(ops.size()),spans,count,scale,size);
    };
    auto expect=[&](int prefix,std::initializer_list<Interval> ranges) {
        require(plan.prefix==prefix && plan.ranges.size()==ranges.size(),"layer prefix and count");
        size_t i=0;
        for(auto want:ranges) {
            const auto& got=plan.ranges.at(i++);
            require(got.start==want.start && got.end==want.end && got.pass==want.pass,
                    "layer boundaries and painter order");
        }
    };
    auto direct=[&]{ expect(int(ops.size()),{}); };

    // Keep complete contours together. A separator stays in the main pass.
    ops={fill,path,curve,end,path,end,path,curve,end,fill,circle,circle,minus,
         circle,circle,minus,plus,fill};
    require(build(),"icon and adjacent circular keys");
    expect(1,{{1,9,Pass::Compact},{9,10,Pass::Direct},{10,13,Pass::Compact},
              {13,17,Pass::Compact},{17,18,Pass::Direct}});
    ops.resize(6);
    require(build(),"two contours stay direct");
    direct();
    ops={circle,circle,minus,path,curve};
    require(!build(),"incomplete contour discards earlier candidates");
    direct();
    ops.push_back(end);
    const int32_t split[]={5,6};
    require(!build(1.,split,1),"dense boundary cannot split a contour");
    direct();

    // Curve handles and stroke widths can exceed the texture budget even
    // when all visible endpoints fit. The limit includes pixel rounding.
    ops={path,curve,end,path,end,path,end};
    ops[1].a=141; // (121 + 4 + 2) * 2 + 2 = 256 physical pixels
    ops[2].a=2;
    require(build(2.),"compact texture at size limit");
    expect(0,{{0,7,Pass::Compact}});
    ops[2].a=2.25;
    require(build(2.),"stroke exceeds physical limit");
    direct();
    ops[2].a=2;
    require(build(2.5),"higher DPR exceeds limit");
    direct();
    ops[1].a=-1;
    require(build(),"clipped curve stays direct");
    direct();
    ops={circle,circle,minus};
    ops[0].y=ops[1].y=565;
    ops[2].y=ops[2].h=593;
    require(build(),"partly clipped circular key stays direct");
    direct();

    // Invalid spans must leave no partial plan, including after a good frame.
    ops.assign(16,fill);
    const int32_t good[]={1,4,7,12};
    const int32_t bad[][4]={{-1,4,7,12},{1,4,7,7},{1,4,7,6},{1,4,3,12},{1,4,7,17}};
    for(const auto& spans:bad) {
        require(build(1.,good,2),"ordered dense spans");
        expect(1,{{1,4,Pass::Dense},{4,7,Pass::Direct},{7,12,Pass::Dense},{12,16,Pass::Direct}});
        require(!build(1.,spans,2),"malformed spans rejected");
        direct();
    }
    require(!build(0.) && !build(1.,nullptr,-1) && !build(1.,nullptr,9),"invalid scale or count");
    direct();

    // Reserve late dense slots before scanning the earlier icon candidates.
    ops.clear();
    for(int i=0;i<10;++i) ops.insert(ops.end(),{circle,circle,minus});
    const int32_t dense[]={30,94,94,158};
    ops.resize(158,fill);
    require(build(1.,dense,2),"bounded layer plan");
    expect(0,{{0,3,Pass::Compact},{3,6,Pass::Compact},{6,9,Pass::Compact},
              {9,12,Pass::Compact},{12,15,Pass::Compact},{15,18,Pass::Compact},
              {18,30,Pass::Direct},{30,94,Pass::Dense},{94,158,Pass::Dense}});
}
