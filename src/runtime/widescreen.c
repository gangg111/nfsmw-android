/* Resolution and HUD adaptation from ThirteenAG's MIT WidescreenFix.
 * Update the original HUD constants and centers, not the x87 camera stack. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "recomp_types.h"
#include "nfs_widescreen.h"
#ifdef __ANDROID__
#include <android/log.h>
#define HUD_LOG(...) __android_log_print(ANDROID_LOG_INFO,"NFSMW",__VA_ARGS__)
#else
#define HUD_LOG(...) (fprintf(stderr,"[NFSMW:HUD] " __VA_ARGS__),fputc('\n',stderr))
#endif
static unsigned render_width,render_height;
static float display_aspect;
static float hud_center=320.f,hud_vcenter=240.f;
static void put_float(uint32_t address,float value){uint32_t bits;memcpy(&bits,&value,sizeof(value));MEM32(address)=bits;}
/* Wider than 4:3: more HUD units across (Hor+). Narrower, like the unfolded
 * inner screen of a foldable (about 1.1:1): the 640 units stay across and the
 * height grows (Vert+), instead of cutting off both sides of the 4:3 layout.
 * 0x8AF9A0 and 0x894B38 are the vertical twins of 0x8AF9A4 and 0x894B40
 * (1/240 and 240, the same FE projection and position code). */
static void update_hud(void){
    float aspect=display_aspect>0.f?display_aspect:4.f/3.f;
    if(aspect>=4.f/3.f){hud_center=240.f*aspect;hud_vcenter=240.f;}
    else{hud_center=320.f;hud_vcenter=320.f/aspect;}
    put_float(0x008AF9A4u,1.f/hud_center);
    put_float(0x00894B40u,hud_center);
    put_float(0x008AF9A0u,1.f/hud_vcenter);
    put_float(0x00894B38u,hud_vcenter);
}

void nfs_widescreen_init(const char *game_root) { (void)game_root; }
void nfs_widescreen_set_display_aspect(float aspect) { display_aspect=aspect>1.f&&aspect<8.f?aspect:0.f; }
void nfs_widescreen_set_resolution(unsigned width, unsigned height) { render_width=width;render_height=height; }

/* The game's own resolution option (g_RacingResolution 0..5 at 0x90181C, six
 * 4:3 modes) becomes a share of the window the game is shown in: cover screen
 * or the unfolded inner screen of a foldable, whichever is current when the
 * game applies its mode (0x6DB0D0, also after a lost device). The menu labels
 * (OPT_VO_PC_RES_* in the language file) show the size that index gives. */
static volatile unsigned window_width,window_height;
static const unsigned resolution_percent[6]={50,60,70,75,85,100};
static const uint32_t resolution_label_hash[6]={0xDCCBD59Eu,0x6D6BB416u,0xA7470774u,0x4EF21B32u,0x2D31055Au,0x76667B12u};
static uint32_t resolution_label;   /* guest buffer, 16 bytes per index */
void nfs_widescreen_set_display_size(unsigned width, unsigned height) {
    window_width=width>height?width:height;window_height=width>height?height:width;
}
int nfs_widescreen_resolution_size(unsigned index, unsigned *width, unsigned *height) {
    unsigned w=window_width,h=window_height;
    if(!w||!h)return 0;
    if(index>5u)index=5u;
    *width=(w*resolution_percent[index]/100u+1u)&~1u;
    *height=(h*resolution_percent[index]/100u+1u)&~1u;
    return 1;
}
static void apply_resolution(void){
    unsigned w,h;
    if(nfs_widescreen_resolution_size(MEM32(0x0090181Cu),&w,&h)){
        MEM32(MEM32(g_esp+4))=w;MEM32(MEM32(g_esp+8))=h;
        if(display_aspect>0.f)display_aspect=(float)window_width/(float)window_height;
        HUD_LOG("Resolution option %u: %ux%u (window %ux%u)",MEM32(0x0090181Cu),w,h,window_width,window_height);
    }else if(render_width&&render_height){
        MEM32(MEM32(g_esp+4))=render_width;MEM32(MEM32(g_esp+8))=render_height;
    }
}
/* At the returns of the string lookup 0x56BB80 (hash in edx, text in eax). */
static void resolution_label_text(void){
    for(unsigned i=0;i<6u;++i){
        unsigned w,h;
        if(g_edx!=resolution_label_hash[i]||!nfs_widescreen_resolution_size(i,&w,&h))continue;
        if(!resolution_label&&!(resolution_label=nfs_guest_alloc(6u*16u)))return;
        char text[16];snprintf(text,sizeof text,"%ux%u",w,h);
        memcpy((void*)ADDR(resolution_label+i*16u),text,strlen(text)+1);
        g_eax=resolution_label+i*16u;
        return;
    }
}
int nfs_widescreen_hud_entries(void) { return 0; }
/* Minimap vertical move (Android: the bottom-left corner sits under the
 * steering thumb). Minimap::AdjustForWidescreen (0x5678A0) moves the map
 * horizontally through its local X (+0xB8) and five FE children (+0x3C, +0x40,
 * +0x44, +0x48, +0x90; object data +0x2C, X at +0x1C); the same objects carry Y
 * at +0xBC and data +0x20, and the radar icons add the pivot pair at 0x91CF04
 * (X) / 0x91CF08 (Y, otherwise unused and 0). */
static float minimap_offset;
static uint32_t minimap_object;
static float minimap_applied,minimap_written_y;
static float get_float(uint32_t address){float value;uint32_t bits=MEM32(address);memcpy(&value,&bits,sizeof(value));return value;}
/* The round frame (and other art centred on the map) is not referenced by the
 * Minimap. TRACK_MAP0..3 are tiles inside an FE group of the HUD package; the
 * frame is a sibling of that group. Packages: FEngine = [[0x91CADC]], package
 * lists with heads at +0xE0 and +0xF0 (FEPackage: next +4, name +0xC, objects
 * +0x4C). FEObject: next +4, NameHash +0x10, Type +0x18 (5 = group, children
 * +0x64), data +0x2C (X +0x1C, Y +0x20). Every sibling of the map group
 * centred on it, that the Minimap does not place itself, moves with the map.
 * The first pass logs that list for diagnosis. */
static int minimap_frame_logged;
static int minimap_owns(uint32_t minimap,uint32_t object){
    for(uint32_t k=0x30u;k<0x130u;k+=4u)if(MEM32(minimap+k)==object)return 1;
    return 0;
}
static int guest_names_equal(uint32_t a,uint32_t b){
    for(unsigned i=0;i<128u;++i){
        int x=MEM8(a+i),y=MEM8(b+i);
        if(x>='a'&&x<='z')x-=32;
        if(y>='a'&&y<='z')y-=32;
        if(x!=y)return 0;
        if(!x)return 1;
    }
    return 0;
}
static uint32_t hud_package(uint32_t hud){
    uint32_t name=MEM32(hud+0x24u),fe=MEM32(0x0091CADCu),engine=fe?MEM32(fe):0;
    if(!name||!engine)return 0;
    static const uint32_t heads[]={0xe0u,0xf0u};
    for(unsigned h=0;h<2u;++h){
        unsigned guard=0;
        for(uint32_t package=MEM32(engine+heads[h]);package&&guard<256u;package=MEM32(package+4u),++guard){
            uint32_t packageName=MEM32(package+0xcu);
            if(packageName&&guest_names_equal(packageName,name))return package;
        }
    }
    return 0;
}
/* The first object of the list holding the group whose children start with
 * tile (depth-first, as FEPackage::ForAllObjects at 0x5B1560). */
static uint32_t find_map_group(uint32_t first,uint32_t tile,uint32_t* list,unsigned depth,unsigned* budget){
    for(uint32_t object=first;object&&*budget;object=MEM32(object+4u),--*budget){
        if(MEM32(object+0x18u)!=5u)continue;
        uint32_t children=MEM32(object+0x64u);
        if(children==tile){*list=first;return object;}
        if(depth<8u&&children){uint32_t found=find_map_group(children,tile,list,depth+1u,budget);if(found)return found;}
    }
    return 0;
}
/* HUD package objects can outlive a Minimap: remember what was written so a
 * later pass starts from the original Y instead of moving them twice. */
static struct {uint32_t data;float original,written;} frame_moves[64];
static void move_frame_object(uint32_t data){
    float y=get_float(data+0x20u);
    unsigned slot=0;
    for(;slot<64u&&frame_moves[slot].data;++slot)if(frame_moves[slot].data==data)break;
    if(slot==64u)slot=63u;
    if(frame_moves[slot].data!=data||y!=frame_moves[slot].written){frame_moves[slot].data=data;frame_moves[slot].original=y;}
    frame_moves[slot].written=frame_moves[slot].original+minimap_offset;
    put_float(data+0x20u,frame_moves[slot].written);
}
/* Objects positioned (in absolute HUD units: groups add their position to
 * their children's) within 40 units of the map centre, outside the map group,
 * move with the map: the dark disc and the frame live in other HUD groups. */
static void move_centred(uint32_t first,float ox,float oy,float cx,float cy,uint32_t group,uint32_t minimap,float dy,
                         unsigned depth,unsigned* moved,unsigned* count){
    for(uint32_t object=first;object&&*count<2048u;object=MEM32(object+4u)){
        ++*count;
        uint32_t data=MEM32(object+0x2cu);
        if(object==group||!data||minimap_owns(minimap,object))continue;
        float x=ox+get_float(data+0x1cu),y=oy+get_float(data+0x20u);
        uint32_t type=MEM32(object+0x18u);
        int near=x>cx-40.f&&x<cx+40.f&&y>cy-40.f&&y<cy+40.f;
        if(!minimap_frame_logged)HUD_LOG("minimap hud %*s%08x type=%u at %.1f,%.1f%s",(int)(depth*2u),"",MEM32(object+0x10u),type,x,y,near?" -> moved":"");
        if(near){move_frame_object(data);++*moved;continue;}
        if(type==5u&&depth<6u)move_centred(MEM32(object+0x64u),x,y,cx,cy,group,minimap,dy,depth+1u,moved,count);
    }
}
static void move_minimap_frame(uint32_t hud,uint32_t minimap,float dy){
    uint32_t tile=MEM32(minimap+0x3cu),package=hud_package(hud);
    if(!tile||!package){if(!minimap_frame_logged)HUD_LOG("minimap frame: HUD package not found");minimap_frame_logged=1;return;}
    while(MEM32(tile+8u))tile=MEM32(tile+8u);  /* first child of the map group */
    unsigned budget=8192u;uint32_t list=0;
    uint32_t group=find_map_group(MEM32(package+0x4cu),tile,&list,0u,&budget);
    uint32_t groupData=group?MEM32(group+0x2cu):0;
    if(!groupData){if(!minimap_frame_logged)HUD_LOG("minimap frame: map group not found in the HUD package");minimap_frame_logged=1;return;}
    float cx=get_float(groupData+0x1cu),cy=get_float(groupData+0x20u);
    unsigned moved=0,count=0;
    move_centred(list,0.f,0.f,cx,cy,group,minimap,dy,0u,&moved,&count);
    if(!minimap_frame_logged)HUD_LOG("minimap group %08x at %.1f,%.1f: %u objects visited, %u moved with the map",MEM32(group+0x10u),cx,cy,count,moved);
    minimap_frame_logged=1;
}
/* The map itself (tiles, icons, mask) is drawn from the Minimap's own place, not from kept FE geometry,
 * so the player's HUD layout moves it here as the widescreen adjustment does (dx), with the frame's
 * vertical move (dy). The frame art centred on the map follows the vertical move only: the HUD layout
 * moves its geometry. */
static void move_minimap(uint32_t hud,uint32_t minimap,float dx,float dy,int frame){
    if(frame)move_minimap_frame(hud,minimap,dy);
    static const uint32_t children[]={0x3cu,0x40u,0x44u,0x48u,0x90u};
    for(unsigned i=0;i<sizeof(children)/sizeof(children[0]);++i){
        uint32_t child=MEM32(minimap+children[i]),data=child?MEM32(child+0x2cu):0;
        if(!data)continue;
        put_float(data+0x1cu,get_float(data+0x1cu)+dx);
        if(children[i]!=0x90u)put_float(data+0x20u,get_float(data+0x20u)+dy);
    }
    put_float(minimap+0xb8u,get_float(minimap+0xb8u)+dx);
    put_float(minimap+0xbcu,get_float(minimap+0xbcu)+dy);
    { uint32_t child=MEM32(minimap+0x90u),data=child?MEM32(child+0x2cu):0;
      if(data)MEM32(data+0x20u)=MEM32(minimap+0xbcu); }
}
/* Once per HUD update (FEngHud::SetWideScreenMode entry, ecx = FEngHud). A new
 * Minimap, or one at a reused address whose Y no longer holds what we wrote,
 * starts from the original layout. */
static uint32_t minimap_hud;   /* the last FEngHud seen */
static float minimap_layout_dx,minimap_layout_dy;   /* the player's HUD layout: the move of the map's zone */
static float minimap_applied_x,minimap_written_x,minimap_pivot_x,minimap_pivot_written=1e9f;
static void sync_minimap(uint32_t hud,int frame){
    uint32_t minimap=hud?MEM32(hud+0x320u):0;
    if(!minimap){minimap_object=0;return;}
    if(minimap!=minimap_object||get_float(minimap+0xbcu)!=minimap_written_y||get_float(minimap+0xb8u)!=minimap_written_x){
        minimap_object=minimap;minimap_applied=0.f;minimap_applied_x=0.f;frame=1;}
    float ty=minimap_offset+minimap_layout_dy,tx=minimap_layout_dx;
    if(minimap_applied!=ty||minimap_applied_x!=tx){
        move_minimap(hud,minimap,tx-minimap_applied_x,ty-minimap_applied,frame);minimap_applied=ty;minimap_applied_x=tx;}
    minimap_written_y=get_float(minimap+0xbcu);minimap_written_x=get_float(minimap+0xb8u);
    put_float(0x0091CF08u,minimap_applied);
    /* The radar icons' X pivot: the game's own value plus the layout's move. */
    float pivot=get_float(0x0091CF04u);
    if(pivot!=minimap_pivot_written)minimap_pivot_x=pivot;
    minimap_pivot_written=minimap_pivot_x+minimap_applied_x;put_float(0x0091CF04u,minimap_pivot_written);
}
static void update_minimap(uint32_t hud){minimap_hud=hud;sync_minimap(hud,1);}
void nfs_widescreen_set_minimap_offset(float dy) { minimap_offset=dy; }
void nfs_widescreen_set_frame_rate(unsigned fps) { (void)fps; }
/* The player's HUD layout (the overlay's "Game HUD" editor), the final method of the NFSU2 port
 * (guest_runtime.cpp, hud_targets). Moving the objects' positions (FEObjData +0x1C/+0x20) does not move
 * what is drawn: every FE object keeps the geometry it was built with (object +0x58, the cache) and the
 * draw at 0x5A45B0 reuses it through 0x582C70 until the game marks the object dirty, and most of the HUD
 * is built once. So the geometry itself is moved, at its draw (hook 0x582C75, edi = the cache): the cache
 * keeps a ring of quads (cache +0x18, sentinel in the cache), each node's quad at node +0x10 with x, y every
 * 0x10 bytes and RGBA per vertex at +0x80..+0x8F (alpha +0x83/+0x87/+0x8B/+0x8F), in HUD units that 0x6D1260
 * turns into clip space as x*[0x8AF9A4]-1, y*[0x8AF9A0]-1 (1/hud_center, 1/hud_vcenter): from the screen
 * centre a vertex is at x-hud_center, y-hud_vcenter.
 * Once a frame, while racing (GameFlow 6 at 0x925E90), the top elements of the HUD_* packages are made units
 * (a group whose drawn pieces spread wider than a corner gives its children), units whose drawn boxes touch
 * are glued into blocks and each block goes to the corner of its centre (none across the middle). Every
 * cache of the HUD gets its corner's move as its target; a node remembers the move its geometry carries, so
 * geometry the game builds again starts from the game's place. Game thread (Present and the draws). */
#ifdef __ANDROID__
int nfs_guest_readable(uint32_t va,uint32_t n);
#else
static int nfs_guest_readable(uint32_t va,uint32_t n){(void)va;(void)n;return 1;}
#endif
static float zone_user[6][2];     /* 0..3 corners, 4 top centre, 5 bottom centre */
static float zone_box[6][4];          /* as drawn, from the screen centre in HUD units; x0 > x1: empty */
static float minimap_box[4]={1.f,0.f,0.f,0.f};
static char hud_mode[64],hud_mode_next[64];
static unsigned layout_frames;
static int rd_ok;
static uint32_t rd32(uint32_t va){if(!rd_ok||!nfs_guest_readable(va,4u)){rd_ok=0;return 0;}return MEM32(va);}
static float rdf(uint32_t va){uint32_t v=rd32(va);float f;memcpy(&f,&v,4);return f;}
static uint32_t rd8(uint32_t va){if(!rd_ok||!nfs_guest_readable(va,1u)){rd_ok=0;return 0;}return MEM8(va);}
typedef struct {float x0,y0,x1,y1;} bnd;
static bnd bnd_none(void){bnd b={1e9f,1e9f,-1e9f,-1e9f};return b;}
static int bnd_any(const bnd* b){return b->x1>=b->x0;}
static void bnd_add4(bnd* b,float x0,float y0,float x1,float y1){
    if(x0<b->x0)b->x0=x0;if(y0<b->y0)b->y0=y0;if(x1>b->x1)b->x1=x1;if(y1>b->y1)b->y1=y1;
}
static void bnd_add(bnd* b,const bnd* o){if(bnd_any(o))bnd_add4(b,o->x0,o->y0,o->x1,o->y1);}
/* Per cache: its draw count (cache +0x10) and when it changed, its box at its last draw, its move. */
#define CACHE_SLOTS 4096u
static struct {uint32_t cache,count,changed,seen,box_frame,target_frame;bnd b,soft;float dx,dy;} caches[CACHE_SLOTS];
/* Per node: what its first vertex was left at here and the move it carries then. */
#define NODE_SLOTS 16384u
static struct {uint32_t node,seen;float x,y,dx,dy;} nodes[NODE_SLOTS];
/* Per unit object: its zone this frame. */
#define PLACED_SLOTS 2048u
static struct {uint32_t object,frame;int zone;} placed[PLACED_SLOTS];
static unsigned moved_nodes;
static uint32_t hash_of(uint32_t key){return key*2654435761u;}
static unsigned cache_slot(uint32_t cache,int create){
    unsigned i=hash_of(cache)&(CACHE_SLOTS-1u),stale=CACHE_SLOTS;
    for(unsigned n=0;n<64u;++n,i=(i+1u)&(CACHE_SLOTS-1u)){
        if(caches[i].cache==cache)return i;
        if(!caches[i].cache){if(!create)return CACHE_SLOTS;if(stale==CACHE_SLOTS)stale=i;break;}
        if(stale==CACHE_SLOTS&&layout_frames-caches[i].seen>600u)stale=i;
    }
    if(!create||stale==CACHE_SLOTS)return CACHE_SLOTS;
    memset(&caches[stale],0,sizeof caches[stale]);caches[stale].cache=cache;caches[stale].seen=layout_frames;
    caches[stale].changed=layout_frames-1000u;caches[stale].target_frame=layout_frames-1u;return stale;
}
static unsigned node_slot(uint32_t node,int create){
    unsigned i=hash_of(node)&(NODE_SLOTS-1u),stale=NODE_SLOTS;
    for(unsigned n=0;n<64u;++n,i=(i+1u)&(NODE_SLOTS-1u)){
        if(nodes[i].node==node)return i;
        if(!nodes[i].node){if(!create)return NODE_SLOTS;if(stale==NODE_SLOTS)stale=i;break;}
        if(stale==NODE_SLOTS&&layout_frames-nodes[i].seen>600u)stale=i;
    }
    if(!create||stale==NODE_SLOTS)return NODE_SLOTS;
    memset(&nodes[stale],0,sizeof nodes[stale]);nodes[stale].node=node;return stale;
}
static unsigned placed_slot(uint32_t object,int create){
    unsigned i=hash_of(object)&(PLACED_SLOTS-1u),free=PLACED_SLOTS;
    for(unsigned n=0;n<64u;++n,i=(i+1u)&(PLACED_SLOTS-1u)){
        if(placed[i].object==object&&placed[i].frame==layout_frames)return i;
        if(placed[i].frame!=layout_frames){if(free==PLACED_SLOTS)free=i;if(!placed[i].object)break;}
    }
    if(!create||free==PLACED_SLOTS)return PLACED_SLOTS;
    placed[free].object=object;placed[free].frame=layout_frames;return free;
}
/* The draw of a cache counts at cache +0x10: a piece is drawn when that count changed lately (the HUD keeps
 * unused pieces as hidden objects and parks others off the screen). */
static int drawn_now(uint32_t object){
    uint32_t cache=rd32(object+0x58u);
    if(!rd_ok||!cache)return 0;
    uint32_t count=rd32(cache+0x10u);
    if(!rd_ok)return 0;
    unsigned i=cache_slot(cache,0);
    if(i==CACHE_SLOTS){i=cache_slot(cache,1);if(i<CACHE_SLOTS)caches[i].count=count;return 0;}
    caches[i].seen=layout_frames;
    if(caches[i].count!=count){caches[i].count=count;caches[i].changed=layout_frames;}
    return layout_frames-caches[i].changed<=10u;
}
/* The ring of quads of a kept geometry, when it closes (the cache may be half made or freed). */
static int ring_ok(uint32_t cache){
    uint32_t ring=cache+0x18u,node=rd32(ring);unsigned guard=0;
    while(node&&node!=ring&&rd_ok&&guard<256u){node=rd32(node);++guard;}
    return rd_ok&&node==ring;
}
static int is_minimap_texture(uint32_t cache,uint32_t node){
    uint32_t tex=rd32(node+0xb0u);if(!tex)tex=rd32(cache+0x14u);
    return tex&&rd32(tex+0x24u)==0x40CDC515u;   /* "Minimap_Mask" */
}
static bnd minimap_drawn;static unsigned minimap_drawn_frame;
/* Where a kept geometry is drawn, without the move (dx,dy) it carries, from the screen centre. */
static int geometry_bounds(uint32_t cache,bnd* b,bnd* soft,float dx,float dy){
    if(!ring_ok(cache))return 0;
    uint32_t ring=cache+0x18u;unsigned guard=0;
    for(uint32_t node=rd32(ring);node&&node!=ring&&rd_ok&&guard<256u;node=rd32(node),++guard){
        uint32_t q=node+0x10u;
        /* A quad whose four colours are all clear shows nothing. */
        uint32_t alpha=rd8(q+0x83u)|rd8(q+0x87u)|rd8(q+0x8bu)|rd8(q+0x8fu);
        if(!alpha)continue;
        bnd quad=bnd_none();
        for(uint32_t k=0;k<4u;++k){float vx=rdf(q+k*0x10u)-dx-hud_center,vy=rdf(q+k*0x10u+4u)-dy-hud_vcenter;
            if(rd_ok&&vx>-2000.f&&vx<2000.f&&vy>-2000.f&&vy<2000.f)bnd_add4(&quad,vx,vy,vx,vy);}
        if(!bnd_any(&quad))continue;
        if(is_minimap_texture(cache,node)){
            float g=10.f;minimap_drawn=quad;minimap_drawn.x0+=dx-g;minimap_drawn.x1+=dx+g;minimap_drawn.y0+=dy-g;minimap_drawn.y1+=dy+g;
            minimap_drawn_frame=layout_frames;
        }
        /* A texture page drawn whole is mostly clear: no HUD piece in a corner is that big. A strip of a
         * page (256 wide) only tells how high its piece reaches. */
        float w=quad.x1-quad.x0,h=quad.y1-quad.y0;
        int page=w>=220.f&&h>=220.f;
        int strip=!page&&(w>h?w:h)>=250.f&&(w<h?w:h)>=100.f;
        if(strip)bnd_add(soft,&quad);else if(!page)bnd_add(b,&quad);
    }
    return rd_ok;
}
static void move_geometry(uint32_t cache,float dx,float dy){
    if(!ring_ok(cache))return;
    uint32_t ring=cache+0x18u;unsigned guard=0;
    for(uint32_t node=rd32(ring);node&&node!=ring&&rd_ok&&guard<256u;node=rd32(node),++guard){
        uint32_t q=node+0x10u;
        float x=rdf(q),y=rdf(q+4u);if(!rd_ok)return;
        unsigned i=node_slot(node,1);
        float hx=0.f,hy=0.f;
        if(i<NODE_SLOTS&&nodes[i].x==x&&nodes[i].y==y){hx=nodes[i].dx;hy=nodes[i].dy;}
        float mx=dx-hx,my=dy-hy;
        if(mx!=0.f||my!=0.f){
            for(uint32_t k=0;k<4u;++k){uint32_t v=q+k*0x10u;
                put_float(v,get_float(v)+mx);put_float(v+4u,get_float(v+4u)+my);}
            ++moved_nodes;
        }
        if(i<NODE_SLOTS){nodes[i].x=x+mx;nodes[i].y=y+my;nodes[i].dx=dx;nodes[i].dy=dy;nodes[i].seen=layout_frames;}
    }
}
static unsigned draw_hooks;
/* Screens taller than 4:3 (the unfolded Fold) show more than the original 480 units: front-end objects the
 * game parks just above or below that area came into view, such as the "EVENT HANDLER" placeholder text over
 * the movie screen (2026-12-07). A kept geometry wholly outside the 4:3 area is not drawn there: its ring is
 * emptied for this draw (0x582C83 reads cache +0x18 once) and given back after the loop (0x582CD7). HUD
 * pieces the player moved are left alone. */
static uint32_t hidden_cache,hidden_ring;
static unsigned hidden_logs;
static int outside_4_3(uint32_t cache){
    if(hud_vcenter<=240.5f||!ring_ok(cache))return 0;
    uint32_t ring=cache+0x18u;unsigned guard=0;int above=0,below=0,any=0;
    for(uint32_t node=rd32(ring);node&&node!=ring&&rd_ok&&guard<256u;node=rd32(node),++guard){
        uint32_t q=node+0x10u;
        for(uint32_t k=0;k<4u;++k){float vy=rdf(q+k*0x10u+4u)-hud_vcenter;any=1;
            if(vy<-241.f)above=1;else if(vy>241.f)below=1;else return 0;}
    }
    return rd_ok&&any&&!(above&&below);
}
/* 0x582C75: a kept geometry is about to be drawn. */
static void draw_geometry(uint32_t cache){
    ++draw_hooks;
    rd_ok=1;
    unsigned i=cache_slot(cache,0);
    int targeted=hud_mode[0]&&i<CACHE_SLOTS&&caches[i].target_frame==layout_frames;
    if(!targeted){
        if(outside_4_3(cache)){
            if(hidden_logs<20u){++hidden_logs;HUD_LOG("not drawn outside 4:3: cache %08x first y %.0f (centre %.0f)",cache,rdf(rd32(cache+0x18u)+0x14u)-hud_vcenter,hud_vcenter);}
            hidden_cache=cache;hidden_ring=MEM32(cache+0x18u);MEM32(cache+0x18u)=cache+0x18u;
        }
        return;
    }
    float dx=caches[i].dx,dy=caches[i].dy;
    move_geometry(cache,dx,dy);
    bnd b=bnd_none(),soft=bnd_none();
    if(geometry_bounds(cache,&b,&soft,dx,dy)){caches[i].b=b;caches[i].soft=soft;caches[i].box_frame=layout_frames;}
}
static int on_screen(float x,float y){return y>=-hud_vcenter-10.f&&y<=hud_vcenter+10.f&&x>=-hud_center-140.f&&x<=hud_center+140.f;}
/* What an object and its children show: drawn pieces (an image without a drawn box by its size, a text as
 * a 40x16 box around its anchor). Positions are from the screen centre, groups offset their children. */
static bnd subtree(uint32_t object,float px,float py,unsigned depth,int* budget,bnd* soft){
    bnd b=bnd_none();
    if((*budget)--<=0)return b;
    uint32_t type=rd32(object+0x18u),data=rd32(object+0x2cu);
    float x=px+(data?rdf(data+0x1cu):0.f),y=py+(data?rdf(data+0x20u):0.f);
    if(!rd_ok)return b;
    if(data&&on_screen(x,y)&&(type==1u||type==2u)&&drawn_now(object)){
        unsigned i=cache_slot(rd32(object+0x58u),0);
        if(i<CACHE_SLOTS&&layout_frames-caches[i].box_frame<=10u&&caches[i].box_frame){bnd_add(&b,&caches[i].b);bnd_add(soft,&caches[i].soft);}
        else if(type==1u){float w=rdf(data+0x38u),h=rdf(data+0x3cu);if(rd_ok&&w>0.f&&h>0.f&&w<600.f&&h<600.f)bnd_add4(&b,x-w*.5f,y-h*.5f,x+w*.5f,y+h*.5f);}
        else bnd_add4(&b,x-20.f,y-8.f,x+20.f,y+8.f);
    }
    if(type==5u&&depth<8u){unsigned guard=0;
        for(uint32_t child=rd32(object+0x64u);child&&rd_ok&&guard<500u;child=rd32(child+4u),++guard){bnd c=subtree(child,x,y,depth+1u,budget,soft);bnd_add(&b,&c);}}
    return b;
}
typedef struct {uint32_t object;bnd b,soft;float x,y;} hud_unit;
#define UNIT_MAX 512u
static hud_unit units[UNIT_MAX];static unsigned unit_count;
static void collect_units(uint32_t first,float px,float py,unsigned depth,int* budget){
    unsigned guard=0;
    for(uint32_t object=first;object&&rd_ok&&guard<500u&&*budget>0;object=rd32(object+4u),++guard){
        uint32_t type=rd32(object+0x18u),data=rd32(object+0x2cu);
        float x=px+(data?rdf(data+0x1cu):0.f),y=py+(data?rdf(data+0x20u):0.f);
        bnd soft=bnd_none();bnd b=subtree(object,px,py,depth,budget,&soft);
        if(!rd_ok)return;
        int group=type==5u&&depth<8u;
        if(group&&(bnd_any(&b)?(b.x1-b.x0>300.f||b.y1-b.y0>220.f):!on_screen(x,y)))collect_units(rd32(object+0x64u),x,y,depth+1u,budget);
        else if(data&&(bnd_any(&b)||on_screen(x,y))&&unit_count<UNIT_MAX){hud_unit* u=&units[unit_count++];u->object=object;u->b=b;u->soft=soft;u->x=x;u->y=y;}
    }
}
static unsigned unit_root[UNIT_MAX];
static unsigned root_of(unsigned i){while(unit_root[i]!=i)i=unit_root[i]=unit_root[unit_root[i]];return i;}
/* Units whose drawn boxes touch are glued into one block (the speedometer, the minimap with its frame are
 * many separate objects); a block goes to the corner of its centre, one across the middle stays put. */
static void sort_zones(bnd zones[6]){
    unsigned n=unit_count;const float gap=6.f;
    for(unsigned i=0;i<n;++i)unit_root[i]=i;
    for(unsigned i=0;i<n;++i)if(bnd_any(&units[i].b))for(unsigned j=i+1u;j<n;++j)if(bnd_any(&units[j].b)){
        const bnd *p=&units[i].b,*q=&units[j].b;
        if(p->x0-gap<=q->x1&&q->x0-gap<=p->x1&&p->y0-gap<=q->y1&&q->y0-gap<=p->y1)unit_root[root_of(i)]=root_of(j);
    }
    static bnd blocks[UNIT_MAX];bnd softs[6];
    for(unsigned i=0;i<n;++i)blocks[i]=bnd_none();
    for(int z=0;z<6;++z)softs[z]=bnd_none();
    for(unsigned i=0;i<n;++i)bnd_add(&blocks[root_of(i)],&units[i].b);
    for(unsigned i=0;i<n;++i){
        const hud_unit* u=&units[i];
        bnd block=blocks[root_of(i)];
        if(bnd_any(&block)&&(block.x1-block.x0>360.f||block.y1-block.y0>260.f))block=u->b;   /* not glued */
        if(!bnd_any(&block))block=u->soft;
        float cx=bnd_any(&block)?(block.x0+block.x1)*.5f:u->x,cy=bnd_any(&block)?(block.y0+block.y1)*.5f:u->y;
        /* A block across the middle (the radar detector bar) moves with the top or bottom centre zone. */
        int zone=cx>-80.f&&cx<80.f?(cy<0.f?4:5):(cx<0.f?0:1)+(cy<0.f?0:2);
        unsigned s=placed_slot(u->object,1);if(s<PLACED_SLOTS)placed[s].zone=zone;
        bnd_add(&zones[zone],&u->b);bnd_add(&softs[zone],&u->soft);
    }
    for(int z=0;z<6;++z){const bnd* t=&softs[z];if(!bnd_any(t))continue;
        if(!bnd_any(&zones[z])){zones[z]=*t;continue;}
        if(t->x1<zones[z].x0||t->x0>zones[z].x1)continue;
        if(t->y0<zones[z].y0)zones[z].y0=t->y0;if(t->y1>zones[z].y1)zones[z].y1=t->y1;}
}
/* The minimap's frame art (frame_moves, the objects centred on the map): its zone moves the map too, and
 * where it is drawn is the tap target. */
static int is_minimap_frame(uint32_t data){
    if(!data)return 0;
    for(unsigned i=0;i<64u&&frame_moves[i].data;++i)if(frame_moves[i].data==data)return 1;
    return 0;
}
static int minimap_zone_next;static bnd minimap_frame_next;
/* Every kept geometry of the HUD packages gets the move of the unit it belongs to, none outside the units
 * (a piece that left a unit goes back where the game put it). */
static void move_all(uint32_t first,int zone,unsigned depth,int* budget,int frame_parent){
    unsigned guard=0;
    for(uint32_t object=first;object&&rd_ok&&guard<500u&&*budget>0;object=rd32(object+4u),++guard,--*budget){
        unsigned p=placed_slot(object,0);
        int z=p<PLACED_SLOTS?placed[p].zone:zone;
        uint32_t type=rd32(object+0x18u),cache=rd32(object+0x58u);
        if(!rd_ok)return;
        int frame=frame_parent||is_minimap_frame(rd32(object+0x2cu));   /* the frame art is groups (type 5) */
        if(type!=5u&&cache){unsigned i=cache_slot(cache,1);
            if(i<CACHE_SLOTS){caches[i].dx=z>=0?zone_user[z][0]:0.f;caches[i].dy=z>=0?zone_user[z][1]:0.f;caches[i].target_frame=layout_frames;caches[i].seen=layout_frames;
                if(frame){
                    if(z>=0)minimap_zone_next=z;
                    if(caches[i].box_frame&&layout_frames-caches[i].box_frame<=10u&&bnd_any(&caches[i].b))
                        bnd_add4(&minimap_frame_next,caches[i].b.x0+caches[i].dx,caches[i].b.y0+caches[i].dy,caches[i].b.x1+caches[i].dx,caches[i].b.y1+caches[i].dy);
                }}}
        if(type==5u&&depth<8u)move_all(rd32(object+0x64u),z,depth+1u,budget,frame);
    }
}
static int name_is_hud(uint32_t name){
    return name&&(rd8(name)|32)=='h'&&(rd8(name+1u)|32)=='u'&&(rd8(name+2u)|32)=='d'&&rd8(name+3u)=='_';
}
static unsigned hud_logs;
static void hud_zones_tick(void){
    ++layout_frames;
    bnd zones[6];for(int z=0;z<6;++z)zones[z]=bnd_none();
    hud_mode_next[0]=0;
    uint32_t packages[16];unsigned package_count=0;
    rd_ok=1;
    uint32_t fe=rd32(0x0091CADCu),engine=fe?rd32(fe):0;
    if(rd_ok&&rd32(0x00925E90u)==6u&&engine){
        static const uint32_t heads[]={0xe0u,0xf0u};
        for(unsigned h=0;h<2u;++h){
            unsigned guard=0;
            for(uint32_t package=rd32(engine+heads[h]);package&&rd_ok&&guard<256u;package=rd32(package+4u),++guard){
                uint32_t name=rd32(package+0xcu);
                if(!name_is_hud(name)||package_count>=16u)continue;
                if(!hud_mode_next[0]){unsigned i=0;for(;i<63u&&rd8(name+i);++i)hud_mode_next[i]=(char)rd8(name+i);hud_mode_next[i]=0;}
                packages[package_count++]=package;
            }
        }
        unit_count=0;int budget=4000;
        for(unsigned p=0;p<package_count&&rd_ok;++p)collect_units(rd32(packages[p]+0x4cu),0.f,0.f,0u,&budget);
        if(rd_ok){
            sort_zones(zones);
            int move_budget=6000;minimap_zone_next=-1;minimap_frame_next=bnd_none();
            for(unsigned p=0;p<package_count&&rd_ok;++p)move_all(rd32(packages[p]+0x4cu),-1,0u,&move_budget,0);
        }
        if(!rd_ok)hud_mode_next[0]=0;
    }
    /* The map follows its frame's zone (drawn from the Minimap's own place, see sync_minimap). */
    {float dx=0.f,dy=0.f;
     if(hud_mode_next[0]&&minimap_zone_next>=0){dx=zone_user[minimap_zone_next][0];dy=zone_user[minimap_zone_next][1];}
     if(dx!=minimap_layout_dx||dy!=minimap_layout_dy){minimap_layout_dx=dx;minimap_layout_dy=dy;
        if(hud_mode_next[0])sync_minimap(minimap_hud,0);
        HUD_LOG("minimap layout move %.0f,%.0f (zone %d)",dx,dy,minimap_zone_next);}}
    /* The minimap's tap target: where its frame is drawn (moves included), else its mask, from the screen centre. */
    if(hud_mode_next[0]&&bnd_any(&minimap_frame_next)){
        minimap_box[0]=minimap_frame_next.x0;minimap_box[1]=minimap_frame_next.y0;minimap_box[2]=minimap_frame_next.x1;minimap_box[3]=minimap_frame_next.y1;
    }else if(hud_mode_next[0]&&layout_frames-minimap_drawn_frame<=10u){
        minimap_box[0]=minimap_drawn.x0;minimap_box[1]=minimap_drawn.y0;minimap_box[2]=minimap_drawn.x1;minimap_box[3]=minimap_drawn.y1;
    }else{minimap_box[0]=1.f;minimap_box[2]=0.f;}
    if(hud_mode_next[0]&&(strcmp(hud_mode,hud_mode_next)||layout_frames%600u==0u)&&hud_logs<60u){++hud_logs;
        HUD_LOG("HUD layout %s: %u units, %u draw hooks, %u nodes moved; centre %.0f,%.0f; minimap %.0f,%.0f-%.0f,%.0f; zones %.0f,%.0f-%.0f,%.0f | %.0f,%.0f-%.0f,%.0f | %.0f,%.0f-%.0f,%.0f | %.0f,%.0f-%.0f,%.0f",
            hud_mode_next,unit_count,draw_hooks,moved_nodes,hud_center,hud_vcenter,minimap_box[0],minimap_box[1],minimap_box[2],minimap_box[3],
            zones[0].x0,zones[0].y0,zones[0].x1,zones[0].y1,zones[1].x0,zones[1].y0,zones[1].x1,zones[1].y1,
            zones[2].x0,zones[2].y0,zones[2].x1,zones[2].y1,zones[3].x0,zones[3].y0,zones[3].x1,zones[3].y1);}
    for(int z=0;z<6;++z){
        if(!bnd_any(&zones[z])){zone_box[z][0]=1.f;zone_box[z][1]=0.f;zone_box[z][2]=0.f;zone_box[z][3]=0.f;continue;}
        zone_box[z][0]=zones[z].x0+zone_user[z][0];zone_box[z][1]=zones[z].y0+zone_user[z][1];
        zone_box[z][2]=zones[z].x1+zone_user[z][0];zone_box[z][3]=zones[z].y1+zone_user[z][1];
    }
    memcpy(hud_mode,hud_mode_next,sizeof hud_mode);
}
void nfs_hud_set_zone_offsets(const float* dxdy){memcpy(zone_user,dxdy,sizeof zone_user);}
void nfs_hud_layout(float* out,char* mode,unsigned size){
    for(int z=0;z<4;++z)for(int k=0;k<4;++k)out[z*4+k]=zone_box[z][k];
    for(int k=0;k<4;++k)out[16+k]=minimap_box[k];
    for(int z=4;z<6;++z)for(int k=0;k<4;++k)out[20+(z-4)*4+k]=zone_box[z][k];
    if(size){strncpy(mode,hud_mode,size-1u);mode[size-1u]=0;}
}
int nfs_hud_on_screen(void){return hud_mode[0]!=0;}
void nfs_widescreen_apply_frame_rate(void) {hud_zones_tick();}
void nfs_frontend_cursor_units(int on) { (void)on; }
float nfs_widescreen_hud_pos_x(void) { return hud_center; }
/* FixFOV from ThirteenAG's NFSMostWanted.WidescreenFix (MIT), Scaling = 1.
 * The projection (0x6CF400) takes the vertical angle as the horizontal one
 * times the viewport's height/width, so the wider the screen the narrower the
 * vertical view (Vert-): on 20:9 phones the car filled the screen, more so as
 * the speed FOV widened. Like the mod: keep the 4:3 vertical view and widen
 * the horizontal one (Hor+) for the player views 1 and 4; the rear-view mirror
 * (view 3) uses 0.4, reflections (views > 10) keep their projection. */
static double fov_scale[3]={1.0,0.5,1.0};
static void fix_fov_view(uint32_t view){
    float aspect=display_aspect>0.f?display_aspect:4.f/3.f;
    double hor=1.0/(aspect/(4.0/3.0))/1.047485948;
    if(view==1||view==4){fov_scale[0]=hor;fov_scale[1]=0.43434;fov_scale[2]=1.21;}
    else{fov_scale[0]=1.0;fov_scale[1]=0.5;fov_scale[2]=1.0;}
    g_st[0]=view==3?0.4:1.0;
}

#ifdef __ANDROID__
int nfs_movie_skip_take(void);
int nfs_fe_click(uint32_t message,uint32_t object_hash,uint32_t package);
void nfs_race_hud(uint32_t type);
#endif
void recomp_hook(uint32_t va) {
    switch(va){
    /* strncpy-like copy (dest, src, count): the localized-string lookup at
     * 0x56BB80 returns NULL when the player's LANGUAGES files lack the entry
     * (other game editions), and the copy read guest address 0. Copy "". */
    case 0x00460CA0u:
        if(!MEM32(g_esp+8)&&MEM32(g_esp+12)&&MEM32(g_esp+4)){MEM8(MEM32(g_esp+4))=0;MEM32(g_esp+8)=MEM32(g_esp+4);}
        return;
    /* ST0 = viewport height/width, view id in ecx. */
    case 0x006CF4F6u:fix_fov_view(g_ecx);return;
    /* `fdivr [0x89096C]`, `fmul [0x8933D4]`, `fdivr [0x89096C]`: rescale by new/original. */
    case 0x006CF56Cu:g_st[0]*=fov_scale[0]/get_float(0x0089096Cu);return;
    case 0x006CF57Eu:g_st[0]*=fov_scale[1]/get_float(0x008933D4u);return;
    case 0x006CF5E2u:g_st[0]*=fov_scale[2]/get_float(0x0089096Cu);return;
    case 0x006C27F9u:case 0x006C2810u:case 0x006C2827u:
    case 0x006C283Eu:case 0x006C2855u:case 0x006C286Cu:
        apply_resolution();
        update_hud();
        return;
    case 0x0056BBDFu:case 0x0056BBE8u:case 0x0056BBF1u:case 0x0056BBF8u:
        resolution_label_text();
        return;
    case 0x005696C0u:update_minimap(g_ecx);return;
    /* 0x582C70 draws a kept FE geometry (edi = the cache): the player's HUD layout moves it first. */
    case 0x00582C75u:draw_geometry(g_edi);return;
    case 0x00582CD7u:if(hidden_cache&&hidden_cache==g_edi){MEM32(hidden_cache+0x18u)=hidden_ring;hidden_cache=0;}return;
    /* After each original mov [esp+offset],320, before its following Y write. */
    case 0x0056FED8u:put_float(g_esp+0x19c,hud_center);return;
    case 0x00584EFAu:put_float(g_esp+0x90,hud_center);return;
    case 0x00599E84u:put_float(g_esp+0x84,hud_center);return;
    case 0x0059A12Bu:put_float(g_esp+0xc4,hud_center);return;
    case 0x0059A5B6u:case 0x0059A849u:put_float(g_esp+0x94,hud_center);return;
    case 0x005A44D0u:put_float(g_esp+0x64,hud_center);return;
    /* After each original mov [esp+offset],240 (the Y of the same centers). */
    case 0x00584F05u:put_float(g_esp+0x94,hud_vcenter);return;
    case 0x00599E8Fu:put_float(g_esp+0x88,hud_vcenter);return;
    case 0x0059A136u:put_float(g_esp+0xc8,hud_vcenter);return;
    case 0x0059A5C1u:case 0x0059A854u:put_float(g_esp+0x98,hud_vcenter);return;
    case 0x005A44D8u:put_float(g_esp+0x68,hud_vcenter);return;
    /* Original GetCursorPos conversion returns 0..640 x 0..480. HUD coordinates
     * now span 0..2*center; change the result before the game computes deltas. */
    /* 0x542C6E: the movie player (esi, state 5 = playing) just ran its decoder step and reads
     * the new state next. A press while it plays writes 0, the state a finished movie gets:
     * the game then stops the movie and tells its screen it ended (0xC3960EB9, movie_done). */
    /* 0x5B0A69: the front end sends a mouse message to the screens (message, its package, the
     * object under the cursor on the stack): 0xF459B307 press, 0x1E646B2E held, 0x7EABCA56 click.
     * On a scroll arrow the click becomes the arrow key (nfs_fe_click presses it) and all three are
     * dropped, so the menu scrolls once, with its sound. The third argument may be a negative code
     * (-1, -4) instead of an object. */
    /* The race HUD the game sets up (0x6E99C0, its type the argument): 0x5694E0 names its package,
     * types 2, 5 and 6 are HUD_Drag(_Player1/2).fng; 0 removes it. The touch shifter shows in drags. */
    case 0x006E99C0u:
#ifdef __ANDROID__
        nfs_race_hud(MEM32(g_esp+4u));
#endif
        return;
    case 0x005B0A69u:
#ifdef __ANDROID__
        if(MEM32(g_esp+8u)&&MEM32(g_esp+8u)<0xFFFFFF00u&&nfs_fe_click(MEM32(g_esp),MEM32(MEM32(g_esp+8u)+0x10u),MEM32(g_esp+4u)))MEM32(g_esp)=0u;
#endif
        return;
    case 0x00542C6Eu:
#ifdef __ANDROID__
        if(nfs_movie_skip_take())MEM32(g_esi+0x120)=0;
#endif
        return;
    case 0x006C9C5Cu:
        MEM32(g_esi+4)=(uint32_t)((float)(int32_t)MEM32(g_esi+4)*(hud_center/320.f));
        MEM32(g_esi+8)=(uint32_t)((float)(int32_t)MEM32(g_esi+8)*(hud_vcenter/240.f));
        return;
    }
    fprintf(stderr, "Unexpected disabled MW render hook at 0x%08X\n", (unsigned)va);
    abort();
}
