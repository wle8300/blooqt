#pragma once

// Every position, color and triangle must survive packing bit for bit.
static void testIndexed() {
    std::vector<mesh::Vertex> expanded, packed;
    std::vector<quint16> indices;
    auto check = [&](bool expect) {
        require(indexed::pack(expanded,packed,indices)==expect, "index fallback decision");
        if(!expect) {
            require(packed.empty() && indices.empty(), "no stale indices after fallback");
            return;
        }
        require(indices.size()==expanded.size() &&
            packed.size()*sizeof(mesh::Vertex)+indices.size()*sizeof(quint16) <
            expanded.size()*sizeof(mesh::Vertex), "smaller geometry");
        for(size_t i=0;i<indices.size();++i)
            require(indices[i]<packed.size() &&
                    !std::memcmp(&expanded[i],&packed[indices[i]],sizeof(mesh::Vertex)),
                    "lossless triangle stream");
    };
    expanded.resize(21);
    check(false);
    expanded.resize(65535);
    check(true);
    expanded.resize(65538);
    check(false);
    expanded.resize(300);
    for(size_t i=0;i<expanded.size();++i) expanded[i].x=float(i);
    check(false);
    Op ops[]={
        {1,0xffffffff,21,15,33,12,6},
        {2,0x22111111,0,0,13,13},
        {3,0xffaf1234,11,23,24,56,1},
        {4,0xff1299ff,200,125,320,320,5.5,144,228},
        {6,0x16010203,200,125,320,320},
        {7,0,48,170,66,123,99,135,115,177},
        {8,0,0,0,140,215,72,290,51,219},
        {9,0xffacf6ce,0,0,0,0,5}
    };
    for(double dpr:{1.0,1.5,2.0}) {
        for(int i=0;i<7;++i) {
            expanded.clear();
            ops[7].a=(i==6 ? 0 : 5);
            mesh::build(expanded,&ops[std::min(i,5)],i<5 ? 1 : 3,dpr);
            check(true);
        }
    }
}

// Inspect the actual Qt geometry before and after two animation updates.
static void testMeshUpdates() {
    mesh::Buffer v,packed;
    std::vector<quint16> ids;
    gpu::Shape shape;
    const Op segment{1,0xff394956,382,558,72,12,6};
    mesh::build(v,&segment,1,2);
    require(indexed::pack(v,packed,ids),"packed fan segment");
    const auto bytes=packed.size()*sizeof(mesh::Vertex);
    require(shape.submit(packed,ids)==qint64(bytes+ids.size()*2),"initial topology upload");
    auto tint=segment;
    tint.ink=0xff91e5ff;
    qint64 changed=0;
    require(shape.recolor(segment,tint,changed) && changed==qint64(bytes),"recolor keeps indices");
    const auto* g=shape.geometry();
    const auto* vertex=g->vertexDataAsColoredPoint2D();
    v.clear();
    mesh::build(v,&tint,1,2);
    require(v.size()==ids.size() && !std::memcmp(ids.data(),g->indexData(),2*ids.size()),
            "recolor leaves the original topology intact");
    for(size_t i=0;i<v.size();++i)
        require(!std::memcmp(&vertex[ids[i]],&v[i],sizeof(mesh::Vertex)),"recolor preserves the fringe");
    tint.ink=0x7291e5ff;
    require(!shape.recolor(segment,tint,changed),"translucent fill uses normal meshing");
    tint=segment; tint.x+=.125;
    require(!shape.recolor(segment,tint,changed),"moved segment requires new positions");
    Op knob{2,0xfff1f6fb,42,73,12,12};
    require(direct::build(knob,1,packed,ids),"first pointer");
    shape.submit(packed,ids);
    knob.x+=1.75;
    require(direct::build(knob,1,packed,ids) &&
            shape.submit(packed,ids)==qint64(packed.size()*sizeof(mesh::Vertex)),
            "moving pointer preserves indices");
    ids[0]=ids[1];
    require(shape.submit(packed,ids)>qint64(packed.size()*sizeof(mesh::Vertex)),
            "same-sized changed indices still upload");
    v.clear();
    mesh::Stroke(v,1,0xff000000,1).segment({32,34},{32,43});
    require(v.size()==36,"hairline uses four body and eight cap triangles");
}
