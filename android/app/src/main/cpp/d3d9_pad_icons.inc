// The menu bar's keyboard key icons (PC_KEY_ENTER, PC_KEY_1... in GLOBALB.BUN: 32x32 DXT3) shown as
// the pad button that presses that key now (GamepadInput::buttonForScan), in the connected pad's style;
// with no pad they are blank, so touch play shows no keyboard keys. Each texture is recognised when the
// game uploads it, by the FNV-1a hash of its 1024 bytes (scripts/make_pad_icons.py), and rewritten in
// place: the game binds it both directly and through its effects, so the texture itself has to change.
#include "pad_icons_data.inc"
// 0 no pad, 1 Xbox, 2 PlayStation (GameActivity.padGlyph).
std::atomic<int> padIconStyle{0};
uint32_t padIconShown=~0u;
uint32_t padIconState(){
    return uint32_t(padIconStyle.load())|uint32_t(guestDrivingControls())<<2|uint32_t(guestPostRaceMenu())<<3|
           GamepadInput::actionVersion.load()<<4;
}
const uint8_t* padIconBytes(uint8_t scan){
    static const uint8_t blank[1024]={};
    int style=padIconStyle.load();if(style<1||style>2)return blank;
    int button=GamepadInput::buttonForScan(scan,guestDrivingControls(),guestPostRaceMenu());
    return button<0?blank:padIconData[style-1][button];
}
uint32_t padIconHash(const uint8_t* data,uint32_t rows,uint32_t pitch,uint32_t rowBytes){
    uint32_t hash=0x811C9DC5u;
    for(uint32_t row=0;row<rows;++row)for(uint32_t i=0;i<rowBytes;++i)hash=(hash^data[row*pitch+i])*0x01000193u;
    return hash;
}
// At UnlockRect, before the guest's bytes reach the native texture: a key icon's top level takes the icon.
void padIconUpload(uint32_t address,uint32_t subresource,const ResourceLock& lock){
    if(subresource||lock.rows!=8||lock.rowBytes!=128||(lock.flags&D3DLOCK_READONLY))return;
    auto found=objects.find(address);if(found==objects.end()||found->second.kind!=Kind::Texture){return;}
    auto guest=static_cast<uint8_t*>(pointer(lock.guest));uint32_t hash=padIconHash(guest,lock.rows,lock.pitch,lock.rowBytes);
    for(auto& key:padIconKeys)if(key.hash==hash){
        padIconTextures[address]=key.scan;
        const uint8_t* icon=padIconBytes(key.scan);
        for(uint32_t row=0;row<8;++row)std::memcpy(guest+row*lock.pitch,icon+row*128,128);
        static unsigned logged=0;if(++logged<=24)NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Menu key icon %02x recognised (texture %08x)",key.scan,address);
        return;
    }
    padIconTextures.erase(address);
}
// Rewrites a known icon's top level with the current choice.
void padIconWrite(uint32_t address,const uint8_t* icon){
    auto texture=nativeObject<IDirect3DTexture9>(address);
    D3DLOCKED_RECT lock{};if(FAILED(texture->LockRect(0,&lock,nullptr,0)))return;
    auto view=compressionView(address);
    if(view.texture){   // DXT decoded on the CPU: keep the raw copy and decode it
        auto& compressed=*view.texture;auto& raw=compressed.bytes(0,0);uint32_t pitch=compressed.pitch(0);
        for(uint32_t row=0;row<8;++row)std::memcpy(raw.data()+row*pitch,icon+row*128,128);
        decodeDXTRect(compressed.mode(),32,32,raw.data(),raw.size(),0,0,32,32,static_cast<uint8_t*>(lock.pBits),uint32_t(lock.Pitch));
    }else for(uint32_t row=0;row<8;++row)std::memcpy(static_cast<uint8_t*>(lock.pBits)+row*lock.Pitch,icon+row*128,128);
    texture->UnlockRect(0);
}
// Once a frame (BeginScene): when the pad, the screen or the driving assignment changed, every known
// icon is redrawn.
void padIconRefresh(){
    uint32_t state=padIconState();if(state==padIconShown)return;
    padIconShown=state;
    for(auto it=padIconTextures.begin();it!=padIconTextures.end();){
        auto found=objects.find(it->first);
        if(found==objects.end()||found->second.kind!=Kind::Texture){it=padIconTextures.erase(it);continue;}
        padIconWrite(it->first,padIconBytes(it->second));++it;
    }
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Menu key icons: style %d, driving %d, post-race %d (%zu textures)",
                    padIconStyle.load(),int(state>>2&1),int(state>>3&1),padIconTextures.size());
}
