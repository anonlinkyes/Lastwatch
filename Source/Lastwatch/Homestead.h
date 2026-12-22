#pragma once

#include "ArtTypes.h"
#include <cmath>

// Buildings are modelled in metres. Each facade is drawn facing local +X,
// then turned onto its wall. Repeated parts use the same instanced finishes.
namespace Watch::Homestead
{
    constexpr unsigned beam = 0x58372e, oak = 0x92532f, pine = 0xc78648;
    constexpr unsigned iron = 0x263245, brass = 0xe2a250, night = 0x172637;
    constexpr unsigned clay = 0xb94732, ocean = 0x1b5761, jade = 0x278789;
    constexpr unsigned sun = 0xffc04f, cream = 0xf3ce91, glass = 0xffe298;
    constexpr unsigned stone = 0x706565, ash = 0x897870, slate = 0x443e49;
    constexpr float degree = .01745329252f;

    inline void place(Brush& b, std::size_t first, float x, float y, float yaw, float scale = 1.f)
    {
        const float c = std::cos(yaw*degree), s = std::sin(yaw*degree);
        for (auto i = first; i < b.pieces.size(); ++i)
        {
            Piece& p = b.pieces[i];
            const float a = p.x, h = p.y;
            p.x = x + (a*c - h*s)*scale;
            p.y = y + (a*s + h*c)*scale;
            p.z *= scale;
            p.sx *= scale;
            p.sy *= scale;
            p.sz *= scale;
            p.yaw += yaw;
        }
    }

    inline unsigned glaze(unsigned tile, int index)
    {
        if (index % 7 == 0) return tile == clay ? 0x8b3531 : 0x163e4b;
        if (index % 5 == 0) return tile == clay ? 0xd4683c : 0x307573;
        return tile;
    }

    // Courses alternate half-tiles at the ends. Their angle is slightly
    // shallower than the underlying pitch, raising each exposed lower lip.
    inline void roof(Brush& b, unsigned tile, int seed)
    {
        for (int side : {-1, 1})
        {
            const float s = float(side);
            b.box(0, 1.72f*s, 4.21f, 6.16f, 4.88f, .16f, beam, 0, 0, 45*s);
            for (int row = 0; row < 8; ++row)
            {
                const float d = .215f+.43f*row;
                const int stagger = row % 2;
                for (int i = 0; i < 12+stagger; ++i)
                {
                    const float left = i == 0 ? -3.12f : -3.12f+.52f*i-.26f*stagger;
                    const float right = i == 11+stagger ? 3.12f : -2.60f+.52f*i-.26f*stagger;
                    const int n = (row*41 + i*17 + seed + i*row*3 + side) % 101;
                    b.box((left+right)*.5f, d*s, 6.103f-d+.003f*(n%4),
                          right-left-.018f, .587f, .082f, glaze(tile,n), 0, 0, 39*s);
                }
            }
            for (int end : {-1, 1})
            {
                b.box(3.144f*end, 1.723f*s, 4.257f, .177f, 4.974f, .286f, beam, 0, 0, 45*s);
                b.box(3.238f*end, 1.735f*s, 4.276f, .032f, 4.842f, .071f, pine, 0, 0, 45*s);
            }
            b.box(0, 3.421f*s, 2.462f, 6.362f, .162f, .224f, oak);
            b.box(0, 3.519f*s, 2.544f, 6.387f, .069f, .09f, beam);
            for (int k = -3; k <= 3; ++k)
            {
                b.box(.889f*k, 3.114f*s, 2.681f, .147f, 1.227f, .171f, beam, 0, 0, 41*s);
            }
        }
        b.box(0, 0, 6.066f, 6.54f, .242f, .242f, beam, 0, 0, 45);
        for (int i = 0; i < 12; ++i)
            b.tube(-2.97f+i*.54f, 0, 6.112f, .293f, .293f, .521f, glaze(tile,i+seed), 0, 90);
        b.ball(3.291f, 0, 6.139f, .212f, .218f, .218f, brass);
    }

    inline void chimney(Brush& b, float side)
    {
        const float a = -1.32f, d = side*1.47f;
        b.box(a,d,5.274f,.792f,.672f,2.562f,slate);
        for (int i = 0; i < 9; ++i)
        {
            const float z = 4.714f+i*.211f;
            const float split = (i%2 ? .132f : -.132f);
            b.box(a-.205f+split*.5f,d,z,.396f+split,.702f,.19f,i%3 ? stone : ash);
            b.box(a+.205f+split*.5f,d,z,.396f-split,.716f,.19f,i%4 ? ash : stone);
        }
        b.box(a,d,6.562f,.967f,.841f,.162f,slate);
        b.box(a,d,6.698f,1.093f,.959f,.111f,ash);
        for (int i : {-1, 1})
        {
            const float x = a+i*.224f;
            b.tube(x,d,6.928f,.298f,.298f,.397f,clay);
            b.tube(x,d,7.106f,.369f,.369f,.104f,oak);
            b.tube(x,d,7.164f,.24f,.24f,.017f,night);
        }
    }

    inline void dormer(Brush& b, unsigned tile, float turn, float offset)
    {
        const auto first = b.pieces.size();
        b.box(1.973f,0,4.036f,1.061f,1.349f,1.077f,cream);
        b.box(1.698f,0,4.559f,1.607f,.964f,.964f,cream,0,0,45);
        b.box(2.542f,0,4.088f,.127f,.963f,.94f,beam);
        b.box(2.619f,0,4.09f,.052f,.781f,.74f,sun,0,0,0,true);
        b.box(2.665f,0,4.089f,.046f,.074f,.782f,oak);
        b.box(2.672f,0,4.145f,.047f,.835f,.068f,oak);
        b.box(2.589f,0,3.624f,.314f,1.228f,.126f,pine);
        b.box(2.529f,0,4.578f,.147f,1.41f,.11f,beam);
        b.box(2.521f,0,4.866f,.121f,.088f,.493f,beam);
        for (int sign : {-1,1})
        {
            const float s = float(sign);
            b.box(2.521f,.638f*s,4.069f,.115f,.108f,1.022f,oak);
            b.box(1.782f,.474f*s,4.807f,1.973f,1.383f,.127f,beam,0,0,45*s);
            for (int j = 0; j < 3; ++j)
            {
                const float d = .161f+j*.321f;
                b.box(1.794f,d*s,5.416f-d,1.935f,.462f,.104f,glaze(tile,6+j),0,0,39*s);
            }
            b.box(2.784f,.482f*s,4.856f,.143f,1.397f,.172f,pine,0,0,45*s);
        }
        b.tube(1.819f,0,5.402f,.182f,.182f,2.171f,oak,0,90);
        place(b,first,offset,0,turn);
    }

    inline void window(Brush& b, float depth, float center, unsigned paint, bool planter)
    {
        b.box(depth+.051f,center,1.54f,.13f,1.13f,1.389f,beam);
        // Split the warm interior at the transom so the upper panes catch
        // cooler sky light and the lower panes pick up the fire inside.
        b.box(depth+.127f,center,1.354f,.058f,.924f,.828f,sun,0,0,0,true);
        b.box(depth+.126f,center,1.948f,.054f,.924f,.36f,glass,0,0,0,true);
        b.box(depth+.178f,center,1.538f,.059f,.074f,1.217f,oak);
        b.box(depth+.177f,center,1.338f,.051f,.952f,.059f,oak);
        b.box(depth+.181f,center,1.765f,.069f,.986f,.087f,beam);
        b.box(depth+.119f,center,2.234f,.265f,1.323f,.119f,oak);
        b.box(depth+.142f,center,.859f,.352f,1.304f,.134f,pine);
        for (int side : {-1,1})
        {
            const float s = float(side), y = center+.744f*s;
            b.box(depth+.074f,y,1.534f,.097f,.286f,1.265f,paint);
            for (int sign : {-1,1})
                b.box(depth+.134f,y,1.534f+.438f*sign,.055f,.327f,.082f,oak);
            b.box(depth+.131f,y,1.539f,.051f,.069f,.844f,oak,0,0,14*s);
        }
        if (!planter) return;
        b.box(depth+.317f,center,.913f,.342f,1.19f,.218f,oak);
        b.box(depth+.325f,center,1.012f,.394f,1.287f,.072f,pine);
        for (int i = -2; i <= 2; ++i)
        {
            const float y = center+.239f*i;
            b.ball(depth+.37f,y,1.083f,.331f,.313f,.186f,i%2 ? 0x667e45 : 0x528343);
            b.ball(depth+.42f,y,1.191f+.046f*(i%2),.135f,.146f,.135f,i%2 ? sun : clay);
        }
    }

    inline void porch(Brush& b,unsigned tile)
    {
        b.box(2.744f,0,1.353f,.224f,1.269f,2.216f,beam);
        for (int i = -2; i <= 2; ++i)
            b.box(2.871f,.201f*i,1.352f,.049f,.19f,2.046f,i%2 ? oak : pine);
        for (int i : {-1,1})
        {
            b.box(2.918f,-.314f,1.327f+i*.694f,.076f,.48f,.081f,iron);
            b.box(2.946f,-.527f,1.327f+i*.694f,.084f,.087f,.183f,brass);
        }
        b.box(2.911f,0,1.768f,.085f,.539f,.539f,beam,0,0,45);
        b.box(2.959f,0,1.768f,.041f,.396f,.396f,sun,0,0,45,true);
        b.box(2.991f,0,1.768f,.032f,.063f,.565f,oak);
        b.box(2.996f,0,1.768f,.039f,.565f,.063f,oak);
        b.ball(2.984f,.343f,1.194f,.159f,.135f,.134f,brass);
        b.box(3.14f,0,.173f,.973f,1.82f,.346f,slate);
        b.box(3.658f,0,.09f,.426f,1.682f,.182f,stone);
        b.box(3.139f,0,.336f,.926f,1.852f,.088f,ash);
        b.box(3.487f,0,2.403f,.174f,1.803f,.172f,beam);
        b.box(3.102f,0,2.503f,1.018f,1.639f,.101f,pine);
        for (int sign : {-1,1})
        {
            const float s = float(sign);
            b.box(3.468f,s*.792f,1.365f,.149f,.157f,2.104f,oak);
            b.box(3.468f,s*.792f,.483f,.275f,.271f,.297f,stone);
            b.box(3.468f,s*.792f,2.248f,.237f,.241f,.121f,pine);
            b.box(3.468f,s*.612f,2.152f,.093f,.09f,.49f,beam,0,0,-43*s);
            b.box(3.075f,.531f*s,2.773f,1.239f,1.253f,.132f,beam,0,0,31*s);
            for (int j = 0; j < 3; ++j)
            {
                const float d = .181f + .362f*j;
                b.box(3.075f,s*d,3.204f-d*.60f,1.205f,.436f,.089f,glaze(tile,j),0,0,26*s);
            }
            b.box(3.723f,.548f*s,2.812f,.12f,1.304f,.176f,oak,0,0,31*s);
        }
        b.tube(3.118f,0,3.213f,.148f,.148f,1.313f,beam,0,90);
        b.tube(3.568f,0,2.868f,.041f,.041f,.452f,iron);
        b.tube(3.568f,0,2.649f,.212f,.212f,.307f,glass,0,0,0,true);
        b.cone(3.568f,0,2.843f,.369f,.369f,.193f,iron);
        b.tube(3.568f,0,2.514f,.272f,.272f,.076f,brass);
    }

    inline void cottage(Brush& b,float x,float y,float yaw,unsigned tile,float scale)
    {
        const auto first = b.pieces.size();
        const unsigned plaster = tile == clay ? 0xffdb96 : 0xe3ba83;
        const float side = yaw < 0 ? -1.f : 1.f;
        b.box(0,0,.259f,5.46f,5.62f,.518f,slate);
        b.box(0,0,1.805f,5.31f,5.49f,2.684f,plaster);
        b.box(0,0,3.151f,5.267f,3.89f,3.89f,plaster,0,0,45);
        b.box(0,0,.584f,5.577f,5.738f,.147f,beam);
        b.box(0,0,2.403f,5.46f,5.65f,.141f,beam);
        b.box(0,0,3.128f,5.603f,5.688f,.187f,beam);
        for (int face = 0; face < 4; ++face)
        {
            const auto start = b.pieces.size();
            const float span = face%2 ? 5.438f : 5.648f;
            const float depth = face%2 ? 2.745f : 2.655f;
            for (int row = 0; row < 2; ++row)
            {
                for (int j = 0; j < 8+row; ++j)
                {
                    const float left = j == 0 ? -.5f*span : (j-4-.5f*row)*span/8.f;
                    const float right = j == 7+row ? .5f*span : (j-3-.5f*row)*span/8.f;
                    b.box(depth+.104f, (left+right)*.5f, .123f+.257f*row, .146f+.012f*(j%3),
                          right-left-.026f, .233f, (j+row)%3 ? stone : ash);
                }
            }
            if (face%2)
            {
                b.box(depth,0,1.542f,.194f,.173f,1.845f,beam);
                for (int s : {-1,1})
                {
                    window(b,depth,s*1.234f,tile,false);
                    b.box(depth+.079f,2.348f*s,2.f,.124f,.108f,.859f,oak,0,0,-39.f*s);
                }
            }
            else
            {
                // Pegged king-post and paired struts framing the loft light.
                b.box(2.665f,0,4.427f,.159f,.194f,2.583f,beam);
                b.box(2.748f,0,4.291f,.154f,1.155f,1.155f,beam,0,0,45);
                b.box(2.844f,0,4.291f,.082f,.921f,.921f,pine,0,0,45);
                b.box(2.904f,0,4.291f,.056f,.781f,.781f,glass,0,0,45,true);
                b.box(2.953f,0,4.291f,.053f,.079f,1.134f,beam);
                b.box(2.961f,0,4.291f,.06f,1.136f,.078f,beam);
                b.box(3.f,0,4.291f,.046f,.177f,.177f,brass,0,0,45);
                for (int sign : {-1,1})
                {
                    const float s = float(sign);
                    b.box(2.639f,s*2.704f,1.731f,.213f,.225f,2.951f,beam);
                    b.box(2.683f,s*.671f,1.86f,.164f,.144f,2.593f,beam);
                    b.box(2.66f,s*.897f,4.028f,.151f,.122f,1.791f,beam);
                    b.box(2.653f,s*1.681f,3.648f,.124f,.12f,1.042f,beam);
                    b.box(2.694f,s*1.289f,3.685f,.121f,.124f,1.213f,oak,0,0,-40*s);
                    b.box(2.715f,s*1.596f,2.768f,.159f,1.9f,.598f,oak);
                    for (int k = 0; k < 7; ++k)
                        b.box(2.803f,s*(.779f+k*.268f),2.77f,.068f,.212f,.519f,
                              k%2 ? pine : plaster);
                    b.box(2.762f,s*2.61f,3.086f,.62f,.246f,.239f,pine);
                    b.box(2.832f,s*2.619f,2.824f,.11f,.157f,.622f,beam,0,-38);
                    window(b,depth,1.67f*s, tile == clay ? ocean : clay, face == 0);
                }
            }
            place(b,start,0,0,90.f*face);
        }
        roof(b,tile,int(std::abs(x*7+y*11))+7);
        dormer(b,tile,side*90.f,.422f);
        chimney(b,-side);
        porch(b,tile);

        // Split logs under one eave. The sawn ends face the lane.
        b.box(1.776f,3.277f*side,.114f,1.413f,.952f,.228f,beam);
        for (int row = 0; row < 3; ++row)
        {
            for (int j = 0; j < 4-row; ++j)
            {
                const float d = (2.983f + .206f*j + .103f*row)*side;
                const float z = .329f+.179f*row;
                const float length = 1.296f+.084f*((j+row)%3);
                b.tube(1.823f,d,z,.204f,.204f,length,oak,0,90);
                b.tube(1.833f+length*.5f,d,z,.173f,.173f,.034f,pine,0,90);
            }
        }
        for (int k = 0; k < 2; ++k)
        {
            const float bx = -.071f-.782f*k, by = side*3.356f;
            const float h = 1.f-.211f*k;
            b.tube(bx,by,.5f*h,.708f,.708f,h,oak);
            b.tube(bx,by,1.009f*h,.626f,.626f,.044f,pine);
            for (int j = 0; j < 3; ++j)
                b.tube(bx,by,(.134f+j*.372f)*h,.747f,.747f,.062f,iron);
        }
        place(b,first,x,y,yaw,scale);
    }

    inline void belfry(Brush& b,float x,float y)
    {
        const auto first = b.pieces.size();
        b.box(0,0,3.84f,3.985f,3.984f,7.68f,slate);
        for (int face = 0; face < 4; ++face)
        {
            const auto start = b.pieces.size();
            // Stagger the masonry around each corner. Clocks share the
            // same time on all four faces of the tower.
            for (int row = 0; row < 16; ++row)
            {
                for (int i = 0; i < 5; ++i)
                {
                    const int n = (row*19+i*23+face)%11;
                    const float d = (row%2 ? .058f : -.058f);
                    b.box(2.013f+.005f*(n%3),1.64f-.82f*i+d,.232f+.465f*row,
                          .132f,.791f,.441f,n < 3 ? ash : stone);
                }
            }
            b.box(1.94f,1.94f,3.544f,.528f,.528f,7.088f,stone);
            b.box(1.94f,1.94f,.499f,.683f,.683f,.996f,slate);
            for (int sign : {-1,1})
            {
                const float s = float(sign);
                b.box(2.061f,.595f*s,2.439f,.177f,.419f,1.573f,night);
                b.box(2.169f,.595f*s,2.446f,.066f,.165f,1.333f,sun,0,0,0,true);
                b.box(2.133f,1.746f*s,7.374f,.426f,.245f,.693f,oak,0,40);
                b.box(1.939f,1.352f*s,10.101f,.154f,.164f,1.181f,oak,0,0,-49*s);
            }
            b.tube(2.103f,0,5.392f,2.679f,2.679f,.175f,beam,0,90);
            b.tube(2.211f,0,5.392f,2.423f,2.423f,.098f,brass,0,90);
            b.tube(2.269f,0,5.392f,2.178f,2.178f,.055f,ocean,0,90);
            for (int hour = 0; hour < 12; ++hour)
            {
                const float a = 30.f*hour;
                b.box(2.337f,.902f*std::sin(a*degree),5.392f+.902f*std::cos(a*degree),
                      .09f,.077f,hour%3 ? .136f : .282f,cream,0,0,a,true);
            }
            b.box(2.379f,.367f,5.613f,.07f,.106f,.932f,brass,0,0,59);
            b.box(2.401f,-.26f,5.579f,.092f,.126f,.676f,sun,0,0,-54);
            b.ball(2.472f,0,5.392f,.189f,.221f,.221f,brass);
            b.box(2.075f,0,8.648f,.126f,4.255f,.107f,pine);
            for (int k = -5; k <= 5; ++k)
                b.box(2.076f,k*.325f,8.304f,.079f,.079f,.622f,beam);
            place(b,start,0,0,face*90.f);
        }
        b.box(0,0,3.687f,4.397f,4.392f,.226f,slate);
        b.box(0,0,6.994f,4.483f,4.486f,.216f,slate);
        b.box(0,0,7.681f,4.745f,4.747f,.342f,beam);
        b.box(0,0,7.93f,4.645f,4.638f,.164f,pine);
        b.box(0,0,10.646f,4.767f,4.762f,.366f,beam);
        b.box(0,0,10.887f,4.924f,4.916f,.148f,pine);
        for (int sx : {-1,1}) for (int sy : {-1,1})
        {
            b.box(1.837f*sx,1.837f*sy,9.204f,.318f,.318f,2.727f,oak);
            for (int i = 0; i < 2; ++i)
                b.box(1.837f*sx,1.837f*sy,8.371f+1.76f*i,.438f,.438f,.185f,brass);
        }
        b.box(0,0,10.291f,.42f,3.98f,.416f,oak);
        b.tube(0,0,9.697f,1.406f,1.407f,1.031f,brass);
        b.ball(0,0,9.878f,1.403f,1.403f,.84f,brass);
        b.cone(0,0,9.342f,2.233f,2.233f,1.735f,pine);
        b.tube(0,0,8.583f,2.254f,2.254f,.169f,brass);
        b.tube(0,0,9.828f,1.455f,1.455f,.082f,oak);
        b.ball(0,0,8.289f,.465f,.465f,.526f,beam);
        // Tiered flared eaves taper into the brass-tipped steeple.
        b.cone(0,0,12.092f,7.042f,7.042f,2.681f,ocean);
        b.tube(0,0,10.806f,7.098f,7.098f,.119f,night);
        for (int i = 0; i < 6; ++i)
        {
            const float width = 4.029f-.519f*i;
            const float z = 11.45f+.621f*i;
            b.cone(0,0,z+width*.51f,width,width,width*1.02f,i%2 ? ocean : night);
            b.tube(0,0,z,.998f*width,.998f*width,.083f,jade);
        }
        b.ball(0,0,15.795f,.757f,.757f,.757f,brass);
        b.tube(0,0,16.461f,.112f,.112f,2.394f,brass);
        b.ball(0,0,17.706f,.208f,.208f,.208f,brass);
        b.box(1.087f,0,16.836f,2.149f,.089f,1.201f,clay);
        b.box(1.114f,0,16.836f,.617f,.114f,.617f,cream,0,45);
        b.box(1.114f,0,16.836f,.309f,.142f,.309f,clay,0,45);
        for (int sign : {-1,1})
            b.box(2.606f,0,16.836f+.393f*sign,1.031f,.079f,.337f,clay,0,8.f*sign);
        place(b,first,x,y,0);
    }
}
