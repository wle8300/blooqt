#pragma once

static void testTiles()
{
    for (qreal dpr : {1.0, 2.0, 1.5}) {
        QSizeF size(601, 393);
        tiles::Raster cache;
        std::vector<uint8_t> text;
        std::vector<Op> ops = {
            {1, 0xff162335, 0, 0, 650, 435},
            {5, 0xffffffff, 6, 12, 53, 24, 16, 500},
            {5, 0xffffffff, 510, 12, 85, 24, 16, 500},
            {4, 0xffffa851, 220, 80, 145, 152, 9, 145, 110},
            {1, 0xcc348aaa, 425, 212, 93, 92, 12},
            {2, 0xaafab288, 459, 230, 90, 96},
            {7, 0, 48, 170, 66, 123, 99, 135, 115, 177},
            {8, 0, 0, 0, 140, 215, 72, 290, 51, 219},
            {9, 0xffacf6ce, 0, 0, 0, 0, 5}
        };
        auto labels = [&](const QByteArray& first, int padding = 0) {
            const auto packed = QByteArray(padding, ' ') + first + "Stable";
            text.assign(packed.begin(), packed.end());
            ops[1].offset = padding;
            ops[1].length = int(first.size());
            ops[2].offset = padding + ops[1].length;
            ops[2].length = 6;
        };
        enum Work { Full, Partial, None };
        auto check = [&](const char* step, Work work = Partial) {
            cache.sync(size, dpr, ops.data(), int(ops.size()), text);
            // Direct, unclipped replay is independent of the damage algorithm.
            QImage full(qCeil(size.width()*dpr), qCeil(size.height()*dpr),
                        QImage::Format_ARGB32_Premultiplied);
            full.fill(Qt::transparent);
            QPainter painter(&full);
            painter.scale(dpr, dpr);
            paintFrame(painter, ops.data(), int(ops.size()),
                       reinterpret_cast<const char*>(text.data()), int(text.size()));
            painter.end();
            if (cache.image != full) {
                QRect mismatch; int n=0;
                for(int y=0;y<full.height();++y) for(int x=0;x<full.width();++x)
                    if(cache.image.pixel(x,y)!=full.pixel(x,y)){ mismatch|=QRect(x,y,1,1); ++n; }
                qCritical() << "Tile mismatch at DPR" << dpr << step << n << mismatch;
            }
            require(cache.image == full, step);
            const auto& s = cache.stats;
            if (work == Full) require(s.changed == s.total && s.total > 1, "full repaint");
            if (work == Partial) require(s.changed > 0 && s.changed < s.total, step);
            if (work == None) require(!s.changed && !s.painted && !s.bytes && cache.dirty.empty(), step);
        };

        labels("7");
        check("initial image", Full);
        check("unchanged frame", None);
        labels("21°C");
        check("longer UTF-8 label");
        require(cache.stats.changed == 1, "shifted stable label stays cached");
        labels("21°C", 3);
        check("offset-only repack", None);
        ops[3].c = 146;
        check("extend arc through quadrant");
        ops[3].c = 89;
        check("shrink arc");
        ops.insert(ops.begin()+5, Op{3, 0xffef3554, 545, 282, 427, 240, 6});
        check("insert below translucent ellipse");
        ops.erase(ops.begin()+5);
        check("remove stroke");
        ops[4].x -= 63;
        check("move overlapping rectangle");
        ops[7].b = 352;
        check("edit second cubic control point");
        ops[8].a = 0;
        check("close and fill path");
        size = QSizeF(557, 327);
        check("resize with partial edge tiles", Full);
        check("idle after resize", None);
    }
}
