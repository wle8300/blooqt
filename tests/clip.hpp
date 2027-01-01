#pragma once

static void testClips(QQuickWindow& win) {
    QSizeF size(420,260);
    const Op outer{10,0,32,16,92,72,0,0,0,0,0,4};
    const Op inner{10,0,64,40,208,120,0,0,0,0,0,2};
    const Op label{5,0xffffffff,40,50,100,40,16,500,0,0,0,5};
    const Op bg{1,0xff002244,0,0,420,260};
    const Op green{1,0xff00ff00,0,0,420,260};
    const Op red{1,0xffff0000,0,0,420,260};
    const Op tail{1,0xffffff00,130,120,80,32};
    for(qreal dpr:{1.,1.25,1.5,2.}) {
        std::vector<Op> ops={bg,outer,green,inner,red,label,tail};
        gpu::LayerPlan l;
        int32_t spans[2]={2,4};
        require(l.build(ops.data(),ops.size(),spans,1,dpr,size) && l.prefix==7 && l.ranges.empty(),"layers direct");
        std::vector<uint8_t> text={'A','A','A','A','A'};
        tiles::Raster raster;
        auto paint=[&] {
           raster.sync(size,dpr,ops.data(),ops.size(),text);
           QImage full(raster.image.size(), QImage::Format_ARGB32_Premultiplied);
           full.fill(Qt::transparent);
           QPainter p(&full);
           p.scale(dpr,dpr);
           paintFrame(p,ops.data(),ops.size(),reinterpret_cast<char*>(text.data()),text.size());
           p.end();
           require(full==raster.image,"damage equals full");
        };
        paint();
        auto pixel=[&](int x,int y){ return raster.image.pixel(x*dpr,y*dpr); };
        require(pixel(22,18)==bg.ink && pixel(42,18)==green.ink && pixel(124,72)==bg.ink &&
                pixel(110,42)==red.ink && pixel(142,136)==tail.ink,"nested clipping and tail");
        const auto original=raster.image;
        text[4]='W'; paint();
        require(raster.stats.changed>0 && raster.stats.changed<raster.stats.total && raster.image!=original,"same-width edit");
        text.insert(text.begin(),'Z'); ++ops[5].offset; paint();
        require(raster.stats.changed==0,"offset only");
        ops[1].x=160;
        paint();
        require(pixel(110,42)==bg.ink && pixel(180,42)==red.ink,"move old and new damage");
        ops[3].w=0; paint(); require(pixel(180,42)==green.ink,"empty nested clip skipped");
        ops[1].w=0; paint(); require(pixel(180,42)==bg.ink,"empty parent clip skipped");
        tiles::Picture pic;
        pic.assign(ops.data(),ops.size(),text,false);
        require(pic.commands.size()==3 && pic.commands[1].end==6 && pic.bytes==text,"no bounds");
    }
    std::vector<Op> ops={bg,outer,green,inner,red,green,tail};
    gpu::Scene scene;
    auto sync=[&](int total,int changed,bool force=false){
       auto s=scene.sync(&win,ops.data(),ops.size(),{},force);
       require(s.total==total && s.changed==changed && s.commands==int(ops.size()),"gpu stats");
    };
    sync(7,7);
    auto clip=static_cast<QSGClipNode*>(scene.firstChild()->nextSibling());
    require(clip->clipRect()==QRectF(32,16,92,72) && clip->isRectangular(),"outer node");
    sync(7,0);
    ops[4].ink=0xff111111;
    sync(7,1);
    ops[3].y=50;
    sync(7,1);
    ops.erase(ops.begin()+5);
    --ops[1].length; --ops[3].length;
    sync(6,0);
    sync(6,0);
    ops[1].x=68;
    sync(6,1);
    require(clip->clipRect()==QRectF(68,16,92,72),"reused clip node");
    ops={bg,red,tail};
    sync(3,1);
    ops={bg,outer,green,inner,red,green,tail};
    sync(7,5);
    sync(7,7,true);
    ops[1].w=0;
    sync(3,1);
    sync(3,0);
    ops[1].w=92;
    sync(7,5);
    ops.erase(ops.begin()+1,ops.end()-1);
    sync(2,0);
    sync(2,0);
}
