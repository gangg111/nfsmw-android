#include "game_log.h"
#include "host_performance.h"
#include "gpu_turbo.h"
#include "thread_sched_stats.h"
#include <sched.h>
#include <initializer_list>
#include <set>
#include <condition_variable>
#include <exception>
#include "guest_runtime.h"
#include "android_resolution.h"
#include "guest_memory.h"
#include "guest_heap.h"
#include "runtime_log.h"
#include "frame_pacer.h"
#if defined(__ANDROID__) || defined(NFS_D3D9_BACKEND)
#include "d3d9_bridge.h"
#include "nfs_widescreen.h"
#include "game_profile.h"
#endif
#include <array>
#include <cmath>
#include <vector>
#include <map>
#include <memory>
#include <mutex>
#include <fstream>
#include <iterator>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <thread>
#include <atomic>
#include <unistd.h>
#include <pthread.h>
#include <filesystem>
#include <fcntl.h>
#include <sys/stat.h>
#include <cerrno>
#include <deque>
#include <unordered_map>
#ifdef __ANDROID__
#include <aaudio/AAudio.h>
#endif
extern "C" {
#include "recomp_types.h"
#include "pe_format.h"
#include "nfs_runtime.h"

uint32_t g_eax, g_ecx, g_edx, g_esp, g_ebx, g_esi, g_edi, g_ebp;
#ifndef RECOMP_X87_WINDOW
double g_st[8];
#endif
int g_fp_top;
uint16_t g_fpu_cw = 0x027f;
uint16_t g_seg_cs, g_seg_ds, g_seg_es, g_seg_fs, g_seg_gs, g_seg_ss;
uint64_t g_mm[8];
V128 g_xmm[8];
uint32_t g_mxcsr = 0x1f80;
uint32_t g_fs_base, g_gs_base, g_cur_func;
ptrdiff_t g_mem_base;
uint32_t g_icall_trace[ICALL_TRACE_SIZE], g_icall_from[ICALL_TRACE_SIZE];
uint32_t g_icall_trace_idx, g_icall_count;
}

// Defined with guestDrivingControls; guest_modules.inc posts a notice for the player.
void postGuestNotice(const std::string& text);
namespace {
std::atomic<uint32_t> displayWidth{1280},displayHeight{720};
std::atomic<uint32_t> renderWidth{0},renderHeight{0};
std::atomic<unsigned> frameLimit{0};
GpuTurbo gpuTurbo;   // automatic Adreno turbo from the frame intervals (gpu_turbo.h)
std::atomic<uint32_t> presentedFrames{0};  // frames the game presented, for the on-screen telemetry
// The last 256 intervals between presented frames in microseconds, for the telemetry's frame-time graph
std::atomic<uint32_t> frameIntervalNext{0};
std::array<std::atomic<uint32_t>,256> frameIntervals{};
std::string hex(uint32_t va) {
    std::ostringstream out; out << "0x" << std::hex << std::setw(8) << std::setfill('0') << va;
    return out.str();
}
struct GuestStop : std::runtime_error { using std::runtime_error::runtime_error; };
struct State {
    uint32_t eax{}, ecx{}, edx{}, esp{}, ebx{}, esi{}, edi{}, ebp{}, fs{}, gs{}, cur{};
    uint32_t flags[4]{}, mxcsr{0x1f80};
    uint16_t segments[6]{}, cw{0x027f};
    double st[8]{}; int top{};
    uint64_t mm[8]{}; V128 xmm[8]{};
    void save() {
        eax=g_eax; ecx=g_ecx; edx=g_edx; esp=g_esp; ebx=g_ebx; esi=g_esi; edi=g_edi; ebp=g_ebp;
        fs=g_fs_base; gs=g_gs_base; cur=g_cur_func; mxcsr=g_mxcsr;
        flags[0]=g_flag_k; flags[1]=g_flag_a; flags[2]=g_flag_b; flags[3]=g_flag_cf;
        segments[0]=g_seg_cs; segments[1]=g_seg_ds; segments[2]=g_seg_es;
        segments[3]=g_seg_fs; segments[4]=g_seg_gs; segments[5]=g_seg_ss;
        std::memcpy(st,g_st,sizeof st); top=g_fp_top; cw=g_fpu_cw;
        std::memcpy(mm,g_mm,sizeof mm); std::memcpy(xmm,g_xmm,sizeof xmm);
    }
    void load() const {
        g_eax=eax; g_ecx=ecx; g_edx=edx; g_esp=esp; g_ebx=ebx; g_esi=esi; g_edi=edi; g_ebp=ebp;
        g_fs_base=fs; g_gs_base=gs; g_cur_func=cur; g_mxcsr=mxcsr;
        g_flag_k=flags[0]; g_flag_a=flags[1]; g_flag_b=flags[2]; g_flag_cf=flags[3];
        g_seg_cs=segments[0]; g_seg_ds=segments[1]; g_seg_es=segments[2];
        g_seg_fs=segments[3]; g_seg_gs=segments[4]; g_seg_ss=segments[5];
        std::memcpy(g_st,st,sizeof st); g_fp_top=top; g_fpu_cw=cw;
        std::memcpy(g_mm,mm,sizeof mm); std::memcpy(g_xmm,xmm,sizeof xmm);
    }
};
struct Import { std::string name; recomp_func_t function{}; uint64_t calls{}; };
std::unique_ptr<GuestMemory> memory;
std::unique_ptr<GuestHeaps> heaps;
// The guest machine lock: FIFO by ticket and recursive per thread, with the
// std::recursive_mutex interface the scheduler code already uses.
//
// std::recursive_mutex is not fair. The game thread releases the machine
// around imports and every 500 us, then asks for it again at once and usually
// wins; the guest audio mixer thread waited behind it, filled its DirectSound
// ring too late, and the mixer replayed stale data ("the sound loops"). The
// same starvation made the Windows build stutter until native32 got a ticket
// lock. Here every unlock hands the machine to the longest waiter.
//
// The render thread, when renderSpinWait is set, polls for its turn for up to 2 ms before
// sleeping. The CPU governor sets a core's clock from how busy it is: in the U2 port the render
// thread slept about a third of each frame waiting for the machine, so the 4.47 GHz core it ran on
// stayed at 1.40 GHz while the thread needed 19-23 ms of CPU a frame (test 12, Galaxy Z Fold7).
//
// The render thread is told apart by its thread pointer (one register read), not a thread_local:
// in this dlopen'ed library every thread_local read is a TLS descriptor call, and d3dDispatch, the
// machine lock and every import's progress check asked (tlsdesc_resolver_dynamic was 1.1% of the
// render thread in an MW race on a Galaxy A22). The first thread that calls d3dDispatch becomes the
// render thread; MW has exactly one (one "Render thread waits" line per run).
std::atomic<const void*> renderThreadPointer{nullptr};
bool renderSpinWait=false;   // written once by the render thread before it publishes its pointer
inline bool onRenderThread(){return __builtin_thread_pointer()==renderThreadPointer.load(std::memory_order_relaxed);}
#ifdef NFS_DIAGNOSTICS
// Sampling profile of the guest (diagnostic builds): a host thread reads, 1000 times a second, who
// holds the machine, whether the render thread is inside the D3D bridge, and g_cur_func (the lifted
// function running, restored after each call), and logs the hottest game functions every 10 s.
// The lifted code is plain ARM code without symbols in the shipped library, so this is the way to
// see which game functions the render thread's time goes to.
namespace guest_sampler {
std::atomic<int> holder{0};   // 0 nobody, 1 the render thread, 2 another guest thread
std::atomic<int> where{0};    // the render thread: 0 lifted or runtime code, 1 D3D bridge, 2 Present
void start();
}
#define GUEST_SAMPLER(statement) statement
#else
#define GUEST_SAMPLER(statement)
#endif
class MachineMutex {
    std::mutex m_;
    std::condition_variable cv_;
    uint64_t next_=0,serving_=0;
    std::atomic<uint64_t> servingNow_{0};   // serving_, readable without m_ while spinning
    std::thread::id owner_{};
    unsigned depth_=0;
public:
    void lock(){
        const auto me=std::this_thread::get_id();
        std::unique_lock<std::mutex> l(m_);
        if(owner_==me){++depth_;return;}
        const uint64_t ticket=next_++;
        if(serving_!=ticket&&renderSpinWait&&onRenderThread()){
            l.unlock();
            auto until=std::chrono::steady_clock::now()+std::chrono::milliseconds(2);
            for(unsigned spins=0;servingNow_.load(std::memory_order_acquire)!=ticket;++spins){
#if defined(__aarch64__)
                asm volatile("yield");
#endif
                if((spins&255u)==0&&std::chrono::steady_clock::now()>=until)break;
            }
            l.lock();
        }
        cv_.wait(l,[&]{return serving_==ticket;});
        owner_=me;depth_=1;acquired=std::chrono::steady_clock::now();
        GUEST_SAMPLER(guest_sampler::holder.store(onRenderThread()?1:2,std::memory_order_relaxed));
    }
    // When the current owner got the machine; only the owner reads it.
    std::chrono::steady_clock::time_point acquired{};
    bool hasWaiters(){
        std::lock_guard<std::mutex> lock(m_);
        return next_>serving_+1; // the current owner already holds one ticket
    }
    void unlock(){
        {
            std::lock_guard<std::mutex> l(m_);
            if(--depth_)return;
            owner_={};++serving_;servingNow_.store(serving_,std::memory_order_release);
            GUEST_SAMPLER(guest_sampler::holder.store(0,std::memory_order_relaxed));
            if(next_==serving_)return;          // nobody waiting
        }
        cv_.notify_all();
    }
};
MachineMutex machine;
#ifdef NFS_DIAGNOSTICS
void guest_sampler::start(){
    static std::once_flag once;
    std::call_once(once,[]{std::thread([]{
        pthread_setname_np(pthread_self(),"nfs-sampler");
        std::unordered_map<uint32_t,uint32_t> render,other;
        uint32_t samples=0,idle=0,otherCount=0,lifted=0,bridge=0,present=0;
        auto since=std::chrono::steady_clock::now();
        auto top=[](const std::unordered_map<uint32_t,uint32_t>& counts,size_t n,uint32_t total){
            std::vector<std::pair<uint32_t,uint32_t>> sorted(counts.begin(),counts.end());
            std::sort(sorted.begin(),sorted.end(),[](auto& a,auto& b){return a.second>b.second;});
            std::string text;char item[32];
            for(size_t i=0;i<sorted.size()&&i<n;++i){
                std::snprintf(item,sizeof item," %08x %.1f%%",sorted[i].first,100.0*sorted[i].second/(total?total:1));text+=item;}
            return text;};
        for(;;){
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            int holder=guest_sampler::holder.load(std::memory_order_relaxed);
            uint32_t function=__atomic_load_n(&g_cur_func,__ATOMIC_RELAXED);
            ++samples;
            if(holder==0)++idle;
            else if(holder==2){++otherCount;++other[function];}
            else switch(guest_sampler::where.load(std::memory_order_relaxed)){
                case 1:++bridge;break;
                case 2:++present;break;
                default:++lifted;++render[function];break;}
            auto now=std::chrono::steady_clock::now();
            if(now-since<std::chrono::seconds(10))continue;
            auto pct=[&](uint32_t n){return 100.0*n/(samples?samples:1);};
            NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Guest profile: %u samples in %.1f s; machine free %.1f%%, other guest threads %.1f%%, render thread: game code %.1f%%, D3D bridge %.1f%%, Present %.1f%%",
                samples,std::chrono::duration<double>(now-since).count(),pct(idle),pct(otherCount),pct(lifted),pct(bridge),pct(present));
            NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Guest profile render (share of its game code):%s",top(render,40,lifted).c_str());
            NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Guest profile other threads:%s",top(other,12,otherCount).c_str());
            render.clear();other.clear();samples=idle=otherCount=lifted=bridge=present=0;since=now;
        }
    }).detach();});
}
#endif
thread_local std::unique_lock<MachineMutex>* machineLease=nullptr;
thread_local uint32_t guestThreadId=1;
std::vector<Import> imports;
std::map<std::string,uint32_t> modules;
thread_local uint32_t lastError=0;
uint32_t imageBase{}, imageSize{}, entry{};
uint32_t resourceRva{},resourceSize{};
// Set and read under the machine lock with no yield in between (lookup -> call):
// plain globals, not thread_local, which cost a TLS descriptor call per COM call.
uint32_t lastImport{};
std::string hostGameRoot;
std::string guestLanguage="Spanish";
bool guestWidescreen=true;
std::atomic<bool> stopRequested{false};
std::atomic<bool> guestPaused{false};
// memory exists before loadImage() commits the image pages; UI-thread readers wait for this.
std::atomic<bool> guestImageLoaded{false};
// The game asked to quit ("Quit": DestroyWindow, then ExitProcess); the activity closes.
std::atomic<bool> guestQuit{false};
std::chrono::steady_clock::time_point bootDeadline;
std::string guestThreadFault;
bool timerTestActive=false;std::vector<uint32_t> timerTestCalls;
constexpr uint32_t timerTestAddress=0x7b000010u;
uint32_t read32(uint32_t va);
// Stall diagnostics: where each guest thread last handed the machine over and
// what it was waiting for, dumped when the game stops presenting frames.
struct GuestThreadTrace {
    std::atomic<uint32_t> func{0},handle{0},esp{0};std::atomic<const char*> wait{nullptr};
    std::array<std::atomic<uint32_t>,8> held{};  // critical sections this thread owns (outermost entries)
    void hold(uint32_t cs){for(auto& slot:held){uint32_t empty=0;if(slot.compare_exchange_strong(empty,cs))return;}}
    void release(uint32_t cs){for(auto& slot:held){uint32_t value=cs;if(slot.compare_exchange_strong(value,0))return;}}
};
std::mutex threadTracesMutex;
std::map<uint32_t,std::shared_ptr<GuestThreadTrace>> threadTraces;
thread_local std::shared_ptr<GuestThreadTrace> threadTrace;
GuestThreadTrace& currentTrace(){
    if(!threadTrace){threadTrace=std::make_shared<GuestThreadTrace>();std::lock_guard<std::mutex> lock(threadTracesMutex);threadTraces[guestThreadId]=threadTrace;}
    return *threadTrace;
}
void forgetThreadTrace(){std::lock_guard<std::mutex> lock(threadTracesMutex);threadTraces.erase(guestThreadId);threadTrace.reset();}
struct WaitScope {
    WaitScope(const char* what,uint32_t handle){auto& trace=currentTrace();trace.wait=what;trace.handle=handle;}
    ~WaitScope(){currentTrace().wait=nullptr;}
};
std::atomic<int64_t> lastPresentMs{0};
int64_t steadyMs(){return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
void startStallWatch(){
    static std::once_flag started;
    std::call_once(started,[]{std::thread([]{
        int64_t reportedFor=0;
        while(!stopRequested.load()){
            std::this_thread::sleep_for(std::chrono::seconds(2));
            int64_t last=lastPresentMs.load(),idle=steadyMs()-last;
            if(guestPaused.load()||idle<12000||reportedFor==last)continue;
            reportedFor=last;
            NFS_RUNTIME_LOG(ANDROID_LOG_WARN,"NFSMW","Guest stall: no frame for %lld s; guest threads:",static_cast<long long>(idle/1000));
            std::lock_guard<std::mutex> lock(threadTracesMutex);
            for(auto& [id,trace]:threadTraces){
                const char* wait=trace->wait.load();uint32_t handle=trace->handle.load();
                std::string detail,held,callers;
                // Read-only peeks at guest memory from this host thread: stable while the guest is stuck.
                if(wait&&!std::strcmp(wait,"EnterCriticalSection")&&memory&&memory->readable(handle,24))
                    detail=" (owner thread "+std::to_string(read32(handle+12))+", count "+std::to_string(read32(handle+8))+")";
                for(auto& slot:trace->held)if(uint32_t cs=slot.load())held+=" "+hex(cs);
                uint32_t esp=trace->esp.load();
                for(unsigned i=0,found=0;memory&&i<256&&found<10;++i){
                    if(!memory->readable(esp+i*4,4))break;
                    uint32_t value=read32(esp+i*4);
                    if(value>=0x401000u&&value<0x88F2A5u&&recomp_lookup(value)==nullptr){callers+=" "+hex(value);++found;}
                }
                NFS_RUNTIME_LOG(ANDROID_LOG_WARN,"NFSMW","  thread %u at %08x %s %08x%s; holds:%s; stack:%s",id,trace->func.load(),
                    wait?wait:"running",wait?handle:0u,detail.c_str(),held.empty()?" none":held.c_str(),callers.c_str());
            }
        }
    }).detach();});
}
void checkGuestThreadCancellation();
// A lifted loop reaches the hook once per RECOMP_YIELD_EVERY (65536) back edges, which in the U2
// port's streaming and audio threads was 4-5 ms of work: their 500 us slice was never checked while
// the render thread waited. The counter is a plain global (only the machine holder runs lifted
// code), so another thread starts its countdown near the threshold and reaches the hook every 2048
// back edges. The render thread keeps the full count.
void shortenBackEdgeCountdown(){if(g_backedges<RECOMP_YIELD_EVERY-2048u&&!onRenderThread())g_backedges=RECOMP_YIELD_EVERY-2048u;}
void yieldGuestMachine(unsigned milliseconds=0,std::chrono::steady_clock::time_point deadline={}) {
    if(!machineLease||!machineLease->owns_lock())throw GuestStop("Guest scheduler ownership missing");
    {auto& trace=currentTrace();trace.func=g_cur_func;trace.esp=g_esp;}
    State saved;saved.save();machineLease->unlock();
    if(deadline!=std::chrono::steady_clock::time_point{})std::this_thread::sleep_until(deadline);
    else if(milliseconds)std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));else std::this_thread::yield();
    machineLease->lock();saved.load();shortenBackEdgeCountdown();checkGuestThreadCancellation();
}
void pollGuestNetwork();
void checkGuestProgressEvery(unsigned mask);
void checkGuestProgress(){checkGuestProgressEvery(63u);}
// Lifted loops call the hook once per 65536 back edges, so one more in 64 of those calls was 4M
// back edges between clock reads. From a back edge the slice is checked on every call (as in U2).
void checkGuestProgressBackEdge(){checkGuestProgressEvery(0u);}
void checkGuestProgressEvery(unsigned mask) {
    checkGuestThreadCancellation();
    while(guestPaused.load()&&!stopRequested.load())yieldGuestMachine(20);
    if(stopRequested.load())throw GuestStop("Guest execution cancelled");
    // Imports and lifted back edges can reach this hook many times per frame.
    // Keep cancellation immediate, but amortize full register saves and native
    // scheduler handovers over a short time slice rather than every call.
    // One time slice for whichever guest thread holds the machine.
    //
    // Slices count from when this thread acquired the machine (a shared
    // deadline left the incoming thread an expired slice, so it handed the
    // machine straight back). The render thread, the one presenting, gets
    // 3 ms and the others 500 us: every handover wakes the queued threads in
    // turn, and with 500 us slices the Underground 2 render thread spent 56%
    // of its wall time waiting to get the machine back (Redmi Note 8).
    static unsigned checkpoints=0;
    if((++checkpoints&mask)==0){
        auto now=std::chrono::steady_clock::now();
        if(now>bootDeadline)throw GuestStop("CRT bring-up time budget reached at "+hex(g_cur_func));
        auto slice=onRenderThread()?std::chrono::microseconds(3000):std::chrono::microseconds(500);
        if(now-machine.acquired>=slice){pollGuestNetwork();if(machine.hasWaiters())yieldGuestMachine();}
    }
    shortenBackEdgeCountdown();
    if(!guestThreadFault.empty())throw GuestStop(guestThreadFault);
}
constexpr uint32_t importBase = 0x7f000000u;
constexpr uint32_t stackBase = 0x20000000u, stackSize = 16u << 20, tib = 0x21000000u;

void* ptr(uint32_t va, uint64_t bytes) { return memory->address(va, bytes); }
uint32_t read32(uint32_t va) { uint32_t v; std::memcpy(&v, ptr(va,4),4); return v; }
void write32(uint32_t va, uint32_t v) { std::memcpy(ptr(va,4),&v,4); }
uint32_t arg(uint32_t index) { return read32(g_esp + 4 + index*4); }
void ret(uint32_t value, uint32_t argc) { g_eax=value; g_esp+=4+argc*4; }
std::string guestString(uint32_t address) {
    if(!address) return {};
    std::string s;
    for(uint32_t i=0;i<32768;++i) {
        char c=*static_cast<char*>(ptr(address+i,1));
        if(!c) return s;
        s.push_back(c);
    }
    throw GuestStop("Unterminated guest string at "+hex(address));
}
std::string lower(std::string s) {
    std::transform(s.begin(),s.end(),s.begin(),[](unsigned char c){return char(std::tolower(c));}); return s;
}
uint32_t allocate(uint32_t bytes) {
    uint32_t result=heaps->alloc(GuestHeaps::process,8,bytes);
    if(!result) throw GuestStop("Guest allocator exhausted");
    return result;
}
void unsupported() {
    uint32_t index = (lastImport-importBase)/16;
    throw GuestStop("HLE pendiente: " + imports.at(index).name + " desde " + hex(g_cur_func));
}
void getVersion() {
    uint32_t out = arg(0), bytes=read32(out);
    if (bytes != 148 && bytes != 156) { ret(0,1); return; }
    std::memset(ptr(out+4,bytes-4),0,bytes-4);
    write32(out+4,5); write32(out+8,1); write32(out+12,2600); write32(out+16,2);
    if (bytes==156) { auto* p=static_cast<unsigned char*>(ptr(out+148,8)); p[6]=1; }
    ret(1,1);
}
// guest_modules.inc (game DLLs run as lifted code) needs callGuest, so it comes later.
uint32_t loadGuestModule(const std::string& name);
bool freeGuestModule(uint32_t handle);
uint32_t guestModuleHandle(const std::string& name);
bool guestModuleExport(uint32_t handle,const std::string& name,uint32_t& va);
bool isGuestModule(uint32_t handle);
void moduleHandle() {
    if(!arg(0)) { ret(imageBase,1); return; }
    auto name=lower(guestString(arg(0)));
    auto separator=name.find_last_of("/\\"); if(separator!=std::string::npos) name=name.substr(separator+1);
    if(name=="speed2.exe") { ret(imageBase,1); return; }
    if(name.find('.')==std::string::npos) name+=".dll";
    if(uint32_t loaded=guestModuleHandle(name)) { ret(loaded,1); return; }
    auto module=modules.find(name);
    // Asked every frame for d3d9.dll and d3d9d.dll: one line per name, not one per call.
    static std::set<std::string> loggedLookups;
    if(loggedLookups.insert(name).second)
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Module lookup %s",name.c_str());
    if(module==modules.end()) lastError=126;
    ret(module==modules.end()?0:module->second,1);
}
void heapCreate() {
    ret(heaps->create(arg(0),arg(1),arg(2)),3);
}
void heapAlloc() { ret(heaps->alloc(arg(0),arg(1),arg(2)),3); }
void heapFree() { ret(heaps->free(arg(0),arg(2)),3); }
void heapRealloc() { ret(heaps->realloc(arg(0),arg(1),arg(2),arg(3)),4); }
void heapSize() { ret(heaps->size(arg(0),arg(2)),3); }
void heapDestroy() { ret(heaps->destroy(arg(0)),1); }
void getProcessHeap() { ret(GuestHeaps::process,0); }
void getProcAddress();
#if defined(__ANDROID__) || defined(NFS_D3D9_BACKEND)
uint32_t d3dToken{};
void direct3DCreate(){ret(createGuestD3D9(arg(0)),1);}
void freeD3DGuest(uint32_t address){heaps->free(GuestHeaps::process,address);}
void serviceGuestSound();
#ifdef NFS_HOST_DIVERGENCE
#include <dlfcn.h>
// Host-divergence detector (CMakeLists.txt, NFS_HOST_DIVERGENCE): the lifted code
// calls these sanitizer handlers (minimal runtime, our own definitions) for each
// out-of-range float->int conversion, where ARM64 and x86 give different results.
// Hits are counted per call site (return address) and logged as offsets in this
// library, with the guest function that was current, for
// scripts/host_divergence_sites.py. Lock-free: guest threads and the audio
// callback may run lifted code.
namespace host_divergence {
constexpr size_t slots=1024;
std::atomic<uintptr_t> site[slots];
std::atomic<uint32_t> hits[slots],function[slots];
std::atomic<uint32_t> dropped{0};
uint32_t reported[slots];
void record(uintptr_t pc){
    size_t first=(pc>>2)%slots;
    for(size_t probe=0;probe<slots;++probe){
        size_t i=(first+probe)%slots;uintptr_t current=site[i].load(std::memory_order_acquire);
        if(!current){uintptr_t expected=0;
            if(site[i].compare_exchange_strong(expected,pc,std::memory_order_acq_rel)){function[i].store(g_cur_func,std::memory_order_relaxed);current=pc;}
            else current=expected;}
        if(current==pc){hits[i].fetch_add(1,std::memory_order_relaxed);return;}
    }
    dropped.fetch_add(1,std::memory_order_relaxed);
}
// Sites with new hits since the last report: "lib+offset hits=total new=..".
void report(){
    Dl_info self{};if(!dladdr(reinterpret_cast<void*>(&report),&self))return;
    uintptr_t base=reinterpret_cast<uintptr_t>(self.dli_fbase);
    for(size_t i=0;i<slots;++i){uint32_t total=hits[i].load(std::memory_order_relaxed);
        if(total==reported[i])continue;
        NFS_RUNTIME_LOG(ANDROID_LOG_WARN,"NFSMW","Host divergence float-cast-overflow site=+0x%zx func=%08x hits=%u new=%u",
            size_t(site[i].load()-base),function[i].load(std::memory_order_relaxed),total,total-reported[i]);
        reported[i]=total;}
    if(uint32_t lost=dropped.exchange(0))NFS_RUNTIME_LOG(ANDROID_LOG_WARN,"NFSMW","Host divergence: %u hits beyond the site table",lost);
}
}
extern "C" __attribute__((noinline,used,visibility("default"))) void __ubsan_handle_float_cast_overflow_minimal(){
    host_divergence::record(reinterpret_cast<uintptr_t>(__builtin_return_address(0)));}
extern "C" __attribute__((noinline,used,visibility("default"))) void __ubsan_handle_float_cast_overflow_minimal_abort(){
    host_divergence::record(reinterpret_cast<uintptr_t>(__builtin_return_address(0)));}
#endif
// Bridge profile (flag file /sdcard/nfsmw/bridge_profile, read once at start):
// every D3D9/D3DX call is timed, including what DXVK does inside it, and every
// 120 frames the most expensive methods are logged per frame, with the frame's
// own work time (game code + bridge, without the pacer's wait). Tokens:
// 0x7e000000 + kind*0x1000 + method*16 (D3D9), 0x7d800000 + ... (D3DX).
// Layout of struct d3dx_native_profile (d3dx_native/d3dx9_private.h).
extern "C" struct D3dxNativeProfile{
    int enabled;
    unsigned long long deviceCalls,deviceNs,constantCalls,constantNs,preshaderRuns,preshaderNs,preshaderInstructions,setConstantsCalls,setConstantsNs;
    unsigned long long commits,emptyCommits,statesVisited,inputsScanned,constsScanned;
    unsigned long long skippedCommits;   // the same layout as struct d3dx_native_profile in d3dx9_private.h
} d3dx_native_profile;
namespace bridge_profile {
bool enabled(){static const bool on=access("/sdcard/nfsmw/bridge_profile",F_OK)==0;if(on)d3dx_native_profile.enabled=1;return on;}
struct Entry{uint64_t calls=0,ns=0;};
Entry entries[8192];
uint64_t workNs=0,maxWorkNs=0;
unsigned index(uint32_t token){
    if(token-0x7e000000u<0x10000u)return (token-0x7e000000u)/16;
    if(token-0x7d800000u<0x10000u)return 4096+(token-0x7d800000u)/16;
    return 8191;
}
void report(unsigned frames){
    std::vector<unsigned> order;uint64_t total=0,calls=0;
    for(unsigned i=0;i<8192;++i)if(entries[i].calls){order.push_back(i);total+=entries[i].ns;calls+=entries[i].calls;}
    std::sort(order.begin(),order.end(),[](unsigned a,unsigned b){return entries[a].ns>entries[b].ns;});
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Bridge profile: %.3f ms/frame in %.0f calls/frame; frame work %.2f ms avg, %.2f ms max",
        total/1e6/frames,double(calls)/frames,workNs/1e6/frames,maxWorkNs/1e6);
    for(size_t rank=0;rank<order.size()&&rank<20;++rank){unsigned i=order[rank];
        const char* api=i<4096?"d3d9":"d3dx";unsigned local=i%4096;
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Bridge profile %s kind=%u method=%u: %.3f ms/frame, %.1f calls/frame, %.2f us/call",
            api,local/256,local%256,entries[i].ns/1e6/frames,double(entries[i].calls)/frames,entries[i].ns/1e3/entries[i].calls);}
    const auto& fx=d3dx_native_profile;
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Bridge profile d3dx inside: device calls %.3f ms/frame (%.0f calls), of them shader constants %.3f ms (%.0f calls); "
        "set_constants %.3f ms (%.0f calls, device uploads included); preshader %.3f ms (%.0f runs, %.0f instructions)",
        fx.deviceNs/1e6/frames,double(fx.deviceCalls)/frames,fx.constantNs/1e6/frames,double(fx.constantCalls)/frames,
        fx.setConstantsNs/1e6/frames,double(fx.setConstantsCalls)/frames,fx.preshaderNs/1e6/frames,double(fx.preshaderRuns)/frames,
        double(fx.preshaderInstructions)/frames);
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Bridge profile d3dx commits: %.0f/frame, %.0f with no parameter change (returned at once)",
        double(fx.commits)/frames,double(fx.skippedCommits)/frames);
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Bridge profile d3dx commits: %.0f/frame, %.0f with no device call or preshader; per frame %.0f pass states visited, %.0f inputs and %.0f constant sets scanned",
        double(fx.commits)/frames,double(fx.emptyCommits)/frames,double(fx.statesVisited)/frames,double(fx.inputsScanned)/frames,double(fx.constsScanned)/frames);
    d3dx_native_profile=D3dxNativeProfile{};d3dx_native_profile.enabled=1;
    for(auto& entry:entries)entry=Entry{};
    workNs=maxWorkNs=0;
}
#ifdef NFS_DIAGNOSTICS
// Diagnostic builds, without the flag file: every call is counted per method and one in 64 is
// timed (the sample the bridge total already takes), so the costly methods show at no real cost.
Entry sampledEntries[8192];
void reportSampled(unsigned frames){
    std::vector<unsigned> order;uint64_t total=0;
    for(unsigned i=0;i<8192;++i)if(sampledEntries[i].calls){order.push_back(i);total+=sampledEntries[i].ns;}
    std::sort(order.begin(),order.end(),[](unsigned a,unsigned b){return sampledEntries[a].ns>sampledEntries[b].ns;});
    std::string line;char item[96];
    for(size_t rank=0;rank<order.size()&&rank<14;++rank){unsigned i=order[rank];const Entry& e=sampledEntries[i];
        std::snprintf(item,sizeof item,"%s%s %u/%u %.2f ms %.0f calls",rank?"; ":"",i<4096?"d3d9":"d3dx",(i%4096)/256,i%256,
            e.ns/1e6/frames,double(e.calls)/frames);
        line+=item;}
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Bridge sample (per frame, kind/method, ~%.2f ms in all): %s",total/1e6/frames,line.c_str());
    for(auto& entry:sampledEntries)entry=Entry{};
}
#endif
}
void d3dDispatch(){
    // The arguments are read in place on the guest stack (one bounds check)
    // instead of copying 128 bytes for each D3D9 call.
    const uint32_t* args=static_cast<const uint32_t*>(ptr(g_esp+4,128));uint32_t count=0;uint32_t token=d3dToken;
    static uint64_t bridgeCalls=0;static std::chrono::nanoseconds bridgeTime{},presentTime{};
    // Time one call in 64 (and every Present) so the statistic does not cost
    // two clock reads on each of the ~40k calls in a race frame.
    const bool profiling=bridge_profile::enabled(),sampled=(++bridgeCalls&63u)==0;
    bool timed=profiling||sampled||token==0x7e002110u;
    std::chrono::steady_clock::time_point bridgeStart;if(timed)bridgeStart=std::chrono::steady_clock::now();uint32_t result;
    GUEST_SAMPLER(if(onRenderThread())guest_sampler::where.store(token==0x7e002110u?2:1,std::memory_order_relaxed));
    try{result=dispatchGuestD3D9(token,args,&count);}catch(...){
        GUEST_SAMPLER(guest_sampler::where.store(0,std::memory_order_relaxed));
        NFS_RUNTIME_LOG(ANDROID_LOG_ERROR,"NFSMW","D3D9 guest caller=%08x stack=%08x token=%08x self=%08x",g_cur_func,g_esp,token,args[0]);throw;}
    GUEST_SAMPLER(guest_sampler::where.store(0,std::memory_order_relaxed));
    if(timed){auto spent=std::chrono::steady_clock::now()-bridgeStart;
        if(profiling){auto& entry=bridge_profile::entries[bridge_profile::index(token)];++entry.calls;
            entry.ns+=uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(spent).count());}
        if(token==0x7e002110u){bridgeTime+=spent;presentTime+=spent;}else if(sampled)bridgeTime+=spent*64;
#ifdef NFS_DIAGNOSTICS
        if(sampled&&!profiling)bridge_profile::sampledEntries[bridge_profile::index(token)].ns+=
            uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(spent).count())*64;
#endif
        }
#ifdef NFS_DIAGNOSTICS
    if(!profiling)++bridge_profile::sampledEntries[bridge_profile::index(token)].calls;
#endif
    if(token==0x7e002110u){nfs_widescreen_apply_frame_rate();lastPresentMs=steadyMs();startStallWatch();}
    if(token==0x7e002110u&&result==0){
        presentedFrames.fetch_add(1,std::memory_order_relaxed);
        {static std::chrono::steady_clock::time_point lastPresent;auto at=std::chrono::steady_clock::now();
         if(lastPresent.time_since_epoch().count()){
             auto us=std::chrono::duration_cast<std::chrono::microseconds>(at-lastPresent).count();
             uint32_t slot=frameIntervalNext.fetch_add(1,std::memory_order_relaxed);
             frameIntervals[slot%frameIntervals.size()].store(uint32_t(std::min<long long>(us,0xffffffffll)),std::memory_order_relaxed);
             gpuTurbo.frame(us,frameLimit.load(std::memory_order_relaxed));
#ifdef NFS_DIAGNOSTICS   // the "Frame spike" lines: diagnostic builds only
             // A frame more than 1.8 periods after the one before missed the display: log the GPU clock, the
             // render thread's core clock and which threads ran or waited for a core since the last frame.
             static ThreadSchedStats schedStats;schedStats.sample();
             unsigned limit=frameLimit.load(std::memory_order_relaxed);
             long long periodUs=1000000/(limit?limit:60);
             static auto lastSpikeLog=at;static unsigned spikesHeld=0;
             if(us>periodUs*9/5){
                 if(at-lastSpikeLog>=std::chrono::milliseconds(200)){
                     auto readSys=[](const char* path){char text[32]={};int fd=open(path,O_RDONLY|O_CLOEXEC);if(fd<0)return -1L;
                         ssize_t n=::read(fd,text,sizeof text-1);close(fd);return n>0?std::strtol(text,nullptr,10):-1L;};
                     long clock=readSys("/sys/class/kgsl/kgsl-3d0/devfreq/cur_freq"),busy=readSys("/sys/class/kgsl/kgsl-3d0/gpu_busy_percentage");
                     int cpu=sched_getcpu();char path[80];std::snprintf(path,sizeof path,"/sys/devices/system/cpu/cpu%d/cpufreq/scaling_cur_freq",cpu);
                     long khz=cpu>=0?readSys(path):-1;
                     // The core's current ceiling (lowered by thermal limits) and Android's thermal status
                     // (0 none .. 6 shutdown, AThermal API 30), to tell a hot phone from the governor's choice.
                     std::snprintf(path,sizeof path,"/sys/devices/system/cpu/cpu%d/cpufreq/scaling_max_freq",cpu);
                     long ceilingKhz=cpu>=0?readSys(path):-1;
                     int status=androidThermalStatus();
                     NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Frame spike: %.1f ms after the last (period %.1f); GPU %ld MHz %ld%%; render on CPU %d at %ld MHz (ceiling %ld); thermal status %d%s",
                         us/1e3,periodUs/1e3,clock>0?clock/1000000:-1,busy,cpu,khz>0?khz/1000:-1,ceilingKhz>0?ceilingKhz/1000:-1,status,
                         spikesHeld?" (more spikes since the last line)":"");
                     // Per thread "CPU/waiting for a core" in ms over this frame, busiest first.
                     NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Frame spike threads: %s",schedStats.busiest(12).c_str());
                     lastSpikeLog=at;spikesHeld=0;
                 }else ++spikesHeld;
             }
#endif
             }
         lastPresent=at;}
        static FramePacer pacer;
        auto now=std::chrono::steady_clock::now();
        // Work since the frame began, without the pacer's wait, for the system's frame hints.
        static FrameWorkHint frameHint;static std::chrono::steady_clock::time_point frameBegan=now;
        {unsigned limit=frameLimit.load(std::memory_order_relaxed);
         auto work=std::chrono::duration_cast<std::chrono::nanoseconds>(now-frameBegan).count();
         frameHint.reportFrame(work,1000000000ll/(limit?limit:60));
         if(profiling){bridge_profile::workNs+=uint64_t(work);bridge_profile::maxWorkNs=std::max<uint64_t>(bridge_profile::maxWorkNs,uint64_t(work));}}
        auto deadline=pacer.deadline(now,frameLimit.load(std::memory_order_relaxed));
        // The renderer has returned; guest audio/streaming workers can use the
        // machine while this thread waits. Late frames incur no extra delay.
        // No spinning with only two fast cores: on a Galaxy A22 (Helio G80, 2+6) about 15% of the
        // NFSU2 render thread's samples were that spin (simpleperf, U2 test 93); without it the
        // windows under 55 FPS fell from 27% to 8% in a race (U2 test 94).
        if(!renderThreadPointer.load(std::memory_order_relaxed)){CorePolicy policy=CorePolicy::none;performanceCores(&policy);
            renderSpinWait=policy!=CorePolicy::mainThread;renderThreadPointer.store(__builtin_thread_pointer(),std::memory_order_release);
            pthread_setname_np(pthread_self(),"nfs-render");stayOnFastestCores();
            NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Render thread waits for the machine by %s",renderSpinWait?"spinning up to 2 ms":"sleeping");
            GUEST_SAMPLER(guest_sampler::start());}
        if(deadline>now)yieldGuestMachine(0,deadline);
        else if(machine.hasWaiters())yieldGuestMachine();
        frameBegan=std::chrono::steady_clock::now();
        static unsigned frames=0;static auto since=std::chrono::steady_clock::now();
        if(++frames==120){serviceGuestSound();
#ifdef NFS_HOST_DIVERGENCE
            host_divergence::report();
#endif
            if(profiling)bridge_profile::report(frames);
#ifdef NFS_DIAGNOSTICS
            else{static unsigned windows=0;static unsigned sampledFrames=0;sampledFrames+=frames;
                if(++windows%5==0){bridge_profile::reportSampled(sampledFrames);sampledFrames=0;}}
#endif
            auto now=std::chrono::steady_clock::now();double seconds=std::chrono::duration<double>(now-since).count();
            NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Guest D3D9 presentation %.1f FPS over %.2f seconds; bridge ~%.2f ms/frame (present %.2f), %.0f calls/frame",
                frames/seconds,seconds,double(bridgeTime.count())/1e6/frames,double(presentTime.count())/1e6/frames,double(bridgeCalls)/frames);
            frames=0;since=now;bridgeTime=presentTime=std::chrono::nanoseconds{};bridgeCalls=0;}
    }ret(result,count);}
#endif
// threadStart: a thread procedure may be stdcall or cdecl; Windows exits the thread right after either.
uint32_t callGuest(uint32_t va,const uint32_t* args,size_t count,uint32_t cleanup,bool threadStart);
// Braced argument lists stay on the host stack: callbacks run many times a
// frame and a std::vector per call cost a malloc/free pair.
inline uint32_t callGuest(uint32_t va,std::initializer_list<uint32_t> args,uint32_t cleanup=0,bool threadStart=false){return callGuest(va,args.begin(),args.size(),cleanup,threadStart);}
inline uint32_t callGuest(uint32_t va,const std::vector<uint32_t>& args,uint32_t cleanup=0,bool threadStart=false){return callGuest(va,args.data(),args.size(),cleanup,threadStart);}
#include "guest_threads.inc"
#include "guest_files.inc"
#include "guest_kernel.inc"
#include "guest_input.inc"
#include "guest_audio.inc"
#include "guest_network.inc"
#include "guest_msvcrt.inc"
uint32_t terminationTestEvent=0,terminationTestWait=0,terminationTestTerminate=0;
std::set<uint32_t> terminationTestEntered;
void terminationTestEntry(){
    uint32_t mode=arg(0);terminationTestEntered.insert(mode);
    if(mode==2){callGuest(terminationTestTerminate,{0xfffffffeu,93});throw GuestStop("Self termination returned");}
    if(mode==0)callGuest(terminationTestWait,{terminationTestEvent,UINT32_MAX});
    for(;;){checkGuestProgress();yieldGuestMachine(1);}
}
void testGuestThreadTermination(){
    State saved;saved.save();uint32_t savedError=lastError;
    auto imported=[](const char* name){for(uint32_t i=0;i<imports.size();++i)if(imports[i].name==std::string("kernel32.dll!")+name)return importBase+i*16;return 0u;};
    uint32_t create=imported("CreateThread"),terminate=imported("TerminateThread"),wait=imported("WaitForSingleObject"),code=imported("GetExitCodeThread"),close=imported("CloseHandle");
    if(!create||!terminate||!wait||!code||!close)throw GuestStop("Thread termination test imports missing");
    uint32_t data=allocate(16),event=nextEventHandle++;
    eventHandles.emplace(event,std::make_shared<GuestEvent>(GuestEvent{true,false}));
    terminationTestEvent=event;terminationTestWait=wait;terminationTestTerminate=terminate;terminationTestEntered.clear();
    size_t importCount=imports.size();uint32_t start=importBase+uint32_t(importCount)*16;
    imports.push_back({"selfcheck!termination",terminationTestEntry});std::vector<uint32_t> handles;
    auto require=[](bool ok){if(!ok)throw GuestStop("Thread termination regression failed");};
    auto finished=[&](uint32_t handle,uint32_t expected){
        require(callGuest(wait,{handle,2000})==0);
        require(callGuest(code,{handle,data})==1&&read32(data)==expected);
    };
    try{
        require(callGuest(terminate,{0x12345678,1})==0&&lastError==6);
        for(uint32_t mode:{0u,1u,3u}){
            uint32_t handle=callGuest(create,{0,0,start,mode,mode==3?4u:0u,0});require(handle!=0);handles.push_back(handle);
            if(mode!=3){auto until=std::chrono::steady_clock::now()+std::chrono::seconds(2);
                while(!terminationTestEntered.count(mode)){require(std::chrono::steady_clock::now()<until);yieldGuestMachine(1);}}
            require(callGuest(wait,{handle,0})==258);
            require(callGuest(terminate,{handle,40+mode})==1);finished(handle,40+mode);
            require(callGuest(terminate,{handle,999})==1);finished(handle,40+mode);
            if(mode==3)require(!terminationTestEntered.count(mode));
        }
        uint32_t self=callGuest(create,{0,0,start,2,0,0});require(self!=0);handles.push_back(self);finished(self,93);
        for(uint32_t handle:handles)require(callGuest(close,{handle})==1);
        handles.clear();reapGuestThreads();imports.resize(importCount);eventHandles.erase(event);
        heaps->free(GuestHeaps::process,data);saved.load();lastError=savedError;
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Thread termination passed: blocked, running, suspended, self, completed, exit codes, waits and ABI");
    }catch(...){
        for(uint32_t handle:handles){auto t=threadHandles.find(handle);if(t!=threadHandles.end()){t->second->terminateRequested=true;t->second->terminateCode=1;}}
        throw;
    }
}
void testGuestScheduling(){
    State original;original.save();uint32_t savedError=lastError,savedTLS=tlsValues[1087];
    g_eax=0x11223344;g_fs_base=0x21000000;g_st[0]=123.5;g_xmm[7].u64[0]=0x123456789abcdef0ull;
    lastError=111;tlsValues[1087]=0x55;
    bool done=false;std::string failure;
    std::thread worker([&]{
        std::unique_lock<MachineMutex> lease(machine);machineLease=&lease;guestThreadId=9000;
        State fresh;fresh.eax=0xaabbccdd;fresh.fs=0xdead1000;fresh.st[0]=-456.25;fresh.xmm[7].u64[0]=0xfedcba9876543210ull;fresh.load();
        lastError=222;tlsValues[1087]=0xaa;
        try{for(unsigned i=0;i<100;++i){checkGuestProgress();yieldGuestMachine();
            if(g_eax!=0xaabbccdd||g_fs_base!=0xdead1000||g_st[0]!=-456.25||g_xmm[7].u64[0]!=0xfedcba9876543210ull||lastError!=222||tlsValues[1087]!=0xaa)
                throw GuestStop("Guest worker context was not isolated");}}
        catch(const std::exception& error){failure=error.what();}
        forgetThreadTrace();done=true;machineLease=nullptr;
    });
    try{while(!done){checkGuestProgress();yieldGuestMachine(0,std::chrono::steady_clock::now()+std::chrono::milliseconds(1));
        if(g_eax!=0x11223344||g_fs_base!=0x21000000||g_st[0]!=123.5||g_xmm[7].u64[0]!=0x123456789abcdef0ull||lastError!=111||tlsValues[1087]!=0x55)
            failure="Main guest context was not preserved during handover";
    }}catch(const std::exception& error){failure=error.what();}
    machineLease->unlock();worker.join();machineLease->lock();original.load();lastError=savedError;tlsValues[1087]=savedTLS;
    if(!failure.empty())throw GuestStop(failure);
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Guest scheduler passed 100 handovers with separate integer, FS, x87, XMM, TLS and last-error state");
}
void testGuestSoundCaps(){
    State saved;saved.save();
    uint32_t output=allocate(96),device=createSoundObject(1);
    write32(output,96);
    uint32_t result=callGuest(soundMethodBase+0x1000+4*16,{device,output});
    bool ok=result==0&&read32(output)==96&&read32(output+4)==0xf1f&&read32(output+8)==100&&
        read32(output+12)==200000&&read32(output+16)==1&&read32(output+20)==0;
    callGuest(soundMethodBase+0x1000+2*16,{device});heaps->free(GuestHeaps::process,output);saved.load();
    if(!ok)throw GuestStop("DirectSound PCM capabilities regression");
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","DirectSound caps passed: mono/stereo, 8/16-bit, continuous rates, software buffers and guest ABI");
}
recomp_func_t resolveFunction(const std::string& dll, const std::string& name) {
    if((dll=="shfolder.dll"||dll=="shell32.dll")&&name=="SHGetFolderPathA")return shellFolderPath;
    if(dll=="dsound.dll"&&(name=="#1"||name=="DirectSoundCreate"))return directSoundCreate;
    if(dll=="dinput8.dll"&&name=="DirectInput8Create")return directInputCreate;
    if(dll=="gdi32.dll"&&name=="DeleteObject")return deleteGdiObject;
#if defined(__ANDROID__) || defined(NFS_D3D9_BACKEND)
    if(dll=="d3d9.dll"&&name=="Direct3DCreate9")return direct3DCreate;
#endif
    if(dll=="advapi32.dll"&&name=="RegOpenKeyA")return regOpenKeyA;
    if(dll=="advapi32.dll"&&name=="RegOpenKeyExA")return regOpenKeyExA;
    if(dll=="advapi32.dll"&&name=="RegCloseKey")return regCloseKey;
    if(dll=="advapi32.dll"&&name=="RegCreateKeyA")return regOpenKeyA;  // same 3 arguments; the game key exists
    if(dll=="advapi32.dll"&&name=="RegQueryValueExA")return regQueryValueExA;
    if(dll=="advapi32.dll"&&name=="RegSetValueExA")return regSetValueExA;
    if(dll=="ws2_32.dll"||dll=="wsock32.dll"){auto found=networkFunctions.find(name);if(found!=networkFunctions.end())return found->second;}
    if(dll=="msvcrt.dll"){auto found=msvcrtFunctions.find(name);if(found!=msvcrtFunctions.end())return found->second;}
    if(dll=="netapi32.dll"&&name=="Netbios")return netbios;
    if(dll=="tapi32.dll"&&name=="lineInitialize")return lineInitialize;
    if(dll=="tapi32.dll"&&name=="lineShutdown")return lineShutdown;
    if(dll=="user32.dll") {auto found=windowFunctions.find(name);if(found!=windowFunctions.end())return found->second;
        auto extra=windowModuleFunctions.find(name);if(extra!=windowModuleFunctions.end())return extra->second;}
    if(dll=="winmm.dll") {auto found=timerFunctions.find(name);if(found!=timerFunctions.end())return found->second;}
    if (dll == "kernel32.dll") {
        auto resource=resourceFunctions.find(name);if(resource!=resourceFunctions.end())return resource->second;
        auto file=fileFunctions.find(name);if(file!=fileFunctions.end())return file->second;
        auto kernel=kernelFunctions.find(name); if(kernel!=kernelFunctions.end()) return kernel->second;
        auto moduleOnly=kernelModuleFunctions.find(name); if(moduleOnly!=kernelModuleFunctions.end()) return moduleOnly->second;
        if (name=="GetVersionExA") return getVersion;
        if (name=="GetModuleHandleA") return moduleHandle;
        if (name=="HeapCreate") return heapCreate;
        if (name=="HeapAlloc") return heapAlloc;
        if (name=="HeapFree") return heapFree;
        if (name=="HeapReAlloc") return heapRealloc;
        if (name=="HeapSize") return heapSize;
        if (name=="HeapDestroy") return heapDestroy;
        if (name=="GetProcessHeap") return getProcessHeap;
    }
    return unsupported;
}
void getProcAddress() {
    uint32_t module=arg(0),namePointer=arg(1);
    auto found=std::find_if(modules.begin(),modules.end(),[&](auto& m){return m.second==module;});
    auto name=namePointer<=0xffff?"#"+std::to_string(namePointer):guestString(namePointer);
    if(uint32_t va;found==modules.end()&&guestModuleExport(module,name,va)) { ret(va,2); return; }
    if(found==modules.end()) { lastError=isGuestModule(module)?127:126; ret(0,2); return; }
    auto full=found->first+"!"+name;
    for(uint32_t i=0;i<imports.size();++i) if(imports[i].name==full) { ret(importBase+i*16,2); return; }
    // Only advertise exports that are actually implemented, not permissive stubs.
    auto fn=resolveFunction(found->first,name);
    if(fn==unsupported) { lastError=127; ret(0,2); return; }
    uint32_t va=importBase+uint32_t(imports.size())*16;
    imports.push_back({full,fn}); ret(va,2);
}

template<class T> T fileStruct(const std::vector<unsigned char>& file, uint64_t offset) {
    if (offset > file.size() || sizeof(T) > file.size()-offset) throw GuestStop("Truncated PE structure");
    T value{}; std::memcpy(&value,file.data()+offset,sizeof value); return value;
}
void moduleRange(uint32_t size, uint32_t rva, uint64_t bytes) {
    if (rva > size || bytes > uint64_t(size)-rva) throw GuestStop("PE image range invalid");
}
std::string moduleString(uint32_t base, uint32_t size, uint32_t rva) {
    moduleRange(size,rva,1); std::string value;
    for (uint32_t i=rva; i<size && value.size()<512; ++i) {
        char c = *static_cast<char*>(ptr(base+i,1)); if (!c) return value; value.push_back(c);
    }
    throw GuestStop("Unterminated PE import name");
}
void imageRange(uint32_t rva, uint64_t bytes) { moduleRange(imageSize,rva,bytes); }
struct DeferredModuleImport{std::string dll,name;uint32_t slot;};
std::vector<DeferredModuleImport> deferredModuleImports;
bool isLiftedModuleName(const std::string& dll);
uint32_t loadGuestModule(const std::string& name);
bool guestModuleExport(uint32_t handle,const std::string& name,uint32_t& va);
// Writes an import token into every IAT slot of a mapped image (Speed.exe or a game DLL).
void bindImports(uint32_t base, uint32_t size, uint32_t directoryRva, uint32_t directorySize) {
    moduleRange(size,directoryRva,directorySize);
    bool terminated=false;
    for (uint32_t offset=0; uint64_t(offset)+sizeof(pe_import_descriptor)<=directorySize; offset+=sizeof(pe_import_descriptor)) {
        pe_import_descriptor descriptor{};
        std::memcpy(&descriptor,ptr(base+directoryRva+offset,sizeof descriptor),sizeof descriptor);
        if (!descriptor.Name && !descriptor.FirstThunk) { terminated=true; break; }
        auto dll=moduleString(base,size,descriptor.Name);
        std::transform(dll.begin(),dll.end(),dll.begin(),[](unsigned char c){return char(std::tolower(c));});
        if(isLiftedModuleName(dll)){
            // A DLL that runs as lifted code (d3dx9_26.dll): its slots get the
            // export VAs once it is mapped and its DllMain ran (bindDeferredModuleImports).
            uint32_t names=descriptor.OriginalFirstThunk ? descriptor.OriginalFirstThunk : descriptor.FirstThunk;
            for(uint32_t i=0;;++i){
                uint32_t nameRva=names+i*4,iatRva=descriptor.FirstThunk+i*4;
                moduleRange(size,nameRva,4);moduleRange(size,iatRva,4);
                uint32_t thunk=read32(base+nameRva);if(!thunk)break;
                std::string name=(thunk&PE_ORDINAL_FLAG)?"#"+std::to_string(thunk&0xffff):moduleString(base,size,thunk+2);
                deferredModuleImports.push_back({dll,name,base+iatRva});write32(base+iatRva,0);
            }
            continue;
        }
        if(!modules.count(dll)) modules[dll]=0x71000000u+uint32_t(modules.size())*0x10000u;
        uint32_t names=descriptor.OriginalFirstThunk ? descriptor.OriginalFirstThunk : descriptor.FirstThunk;
        for (uint32_t i=0;;++i) {
            uint64_t nameRva=uint64_t(names)+i*4ull, iatRva=uint64_t(descriptor.FirstThunk)+i*4ull;
            if (nameRva>UINT32_MAX || iatRva>UINT32_MAX) throw GuestStop("PE thunk overflow");
            moduleRange(size,uint32_t(nameRva),4); moduleRange(size,uint32_t(iatRva),4);
            uint32_t thunk=read32(base+uint32_t(nameRva)); if (!thunk) break;
            std::string name;
            if (thunk&PE_ORDINAL_FLAG) name="#"+std::to_string(thunk&0xffff);
            else { moduleRange(size,thunk,3); name=moduleString(base,size,thunk+2); }
            if (imports.size()>=4096) throw GuestStop("Too many PE imports");
            if(dll=="msvcrt.dll")if(uint32_t cell=msvcrtData(name)){write32(base+uint32_t(iatRva),cell);continue;}  // data export
            uint32_t va=importBase+uint32_t(imports.size())*16;
            imports.push_back({dll+"!"+name,resolveFunction(dll,name)});
            write32(base+uint32_t(iatRva),va);
        }
    }
    if (!terminated) throw GuestStop("Unterminated PE import descriptors");
}
void loadImage(const char* path) {
    std::ifstream stream(path,std::ios::binary);
    if (!stream) throw GuestStop("Cannot open game PE");
    std::vector<unsigned char> file((std::istreambuf_iterator<char>(stream)),{});
    auto dos=fileStruct<pe_dos_header>(file,0);
    if (dos.e_magic!=0x5a4d || dos.e_lfanew<0) throw GuestStop("Invalid DOS header");
    auto nt=fileStruct<pe_nt_headers32>(file,dos.e_lfanew);
    if (nt.Signature!=0x4550 || nt.FileHeader.Machine!=0x14c || nt.OptionalHeader.Magic!=0x10b ||
        nt.FileHeader.SizeOfOptionalHeader<sizeof(pe_opt_header32)) throw GuestStop("Expected x86 PE32");
    auto opt=nt.OptionalHeader; imageBase=opt.ImageBase; imageSize=opt.SizeOfImage;
    resourceRva=opt.DataDirectory[2].VirtualAddress;resourceSize=opt.DataDirectory[2].Size;
    if (imageBase!=0x400000 || imageSize!=0x678e4e || opt.AddressOfEntryPoint!=0x3c4040)  // speed.exe (Most Wanted, SHA-256 80774c2e...253c)
        throw GuestStop("PE layout does not match generated NFSMW code");
    // The loader maps whole pages: speed.exe's SizeOfImage (0x678E4E) is not
    // page aligned and its last section's raw data runs to 0x679000.
    imageSize=(imageSize+0xfffu)&~0xfffu;
    memory->commit(imageBase,imageSize);
    imageRange(0,opt.SizeOfHeaders);
    if (opt.SizeOfHeaders>file.size()) throw GuestStop("Truncated PE headers");
    std::memcpy(ptr(imageBase,opt.SizeOfHeaders),file.data(),opt.SizeOfHeaders);
    uint64_t sections=uint64_t(dos.e_lfanew)+24+nt.FileHeader.SizeOfOptionalHeader;
    for (uint32_t i=0;i<nt.FileHeader.NumberOfSections;++i) {
        auto sec=fileStruct<pe_section_header>(file,sections+i*sizeof(pe_section_header));
        imageRange(sec.VirtualAddress,std::max(sec.VirtualSize,sec.SizeOfRawData));
        if (uint64_t(sec.PointerToRawData)+sec.SizeOfRawData>file.size()) throw GuestStop("Truncated PE section");
        std::memcpy(ptr(imageBase+sec.VirtualAddress,sec.SizeOfRawData),file.data()+sec.PointerToRawData,sec.SizeOfRawData);
    }
    entry=imageBase+opt.AddressOfEntryPoint;
    // Guest VAs stay fixed; the 64-bit host base is ADDR's offset. No PE
    // relocation toward the host address and no executable x86 mapping.
    auto directory=opt.DataDirectory[PE_DIR_IMPORT];
    bindImports(imageBase,imageSize,directory.VirtualAddress,directory.Size);
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Guest PE mapped: base=%08x size=%08x entry=%08x; %zu imports bound; %u lifted functions",
        imageBase,imageSize,entry,imports.size(),recomp_dispatch_count);
}
uint32_t callGuest(uint32_t va, const uint32_t* args, size_t count, uint32_t cleanup, bool threadStart) {
    State saved; saved.save();
    try {
        recomp_func_t fn=recomp_lookup_manual(va);if(!fn)fn=recomp_lookup(va);
        if (!fn) fn=recomp_lookup_import(va);
        if (!fn) throw GuestStop("No guest function at " + hex(va));
        for (size_t i=count;i--;) { g_esp-=4; write32(g_esp,args[i]); }
        g_esp-=4; write32(g_esp,RECOMP_RETADDR);
        fn(); g_esp+=cleanup;
        if (g_esp!=saved.esp&&!(threadStart&&g_esp+4u*uint32_t(count)==saved.esp)) throw GuestStop("Guest call stack imbalance at " + hex(va));
        uint32_t result=g_eax; saved.load(); return result;
    } catch (...) { saved.load(); throw; }
}
#include "guest_modules.inc"
void timerTestCallback(){timerTestCalls.push_back(arg(0));ret(0,5);}
void testGuestTimers(){
    auto imported=[&](const std::string& name){for(uint32_t i=0;i<imports.size();++i)if(imports[i].name==name)return importBase+i*16;return 0u;};
    uint32_t set=imported("winmm.dll!timeSetEvent"),kill=imported("winmm.dll!timeKillEvent");
    if(!set||!kill){NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Guest timer self-check skipped: the game imports no timeSetEvent/timeKillEvent");return;}
    auto wait=[&](unsigned count){auto until=std::chrono::steady_clock::now()+std::chrono::seconds(2);while(timerTestCalls.size()<count){if(std::chrono::steady_clock::now()>until)throw GuestStop("Timer callback deadline failed");checkGuestProgress();yieldGuestMachine(1);}};
    timerTestActive=true;timerTestCalls.clear();
    try{
        auto first=callGuest(set,{2,0,timerTestAddress,0,0x100});if(!first)throw GuestStop("Timer creation failed");wait(1);
        if(timerTestCalls[0]!=first||timerHandles.count(first))throw GuestStop("One-shot timer retirement failed");
        auto worker=timerWorker->id;
        auto periodic=callGuest(set,{2,0,timerTestAddress,0,0x101});wait(3);
        if(callGuest(kill,{periodic})||timerHandles.count(periodic))throw GuestStop("Periodic timer cancellation failed");
        size_t after=timerTestCalls.size();auto cancelled=callGuest(set,{20,0,timerTestAddress,0,0x100});
        if(callGuest(kill,{cancelled}))throw GuestStop("Pending timer cancellation failed");
        auto until=std::chrono::steady_clock::now()+std::chrono::milliseconds(25);while(std::chrono::steady_clock::now()<until){checkGuestProgress();yieldGuestMachine(1);}
        if(timerTestCalls.size()!=after||!timerHandles.empty()||timerWorker->id!=worker||guestThreads.size()!=1)throw GuestStop("Timer cancellation/worker reuse failed");
        timerTestActive=false;
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Timer worker passed: one-shot, periodic, synchronous cancel, pending cancel, retirement and single-thread reuse");
    }catch(...){timerTestActive=false;for(auto& timer:timerHandles)timer.second->cancelled=true;timerHandles.clear();throw;}
}
void testGuestFileTime(){
    auto imported=[&](const std::string& name){for(uint32_t i=0;i<imports.size();++i)if(imports[i].name==name)return importBase+i*16;return 0u;};
    uint32_t local=imported("kernel32.dll!FileTimeToLocalFileTime"),system=imported("kernel32.dll!FileTimeToSystemTime");
    if(!local||!system){  // the self-check drives the game's own imports; Speed.exe has neither
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Guest FILETIME self-check skipped: the game imports no FILETIME conversion");
        return;
    }
    uint32_t data=allocate(48);uint64_t epoch=116444736000000000ull+1234ull*10000ull;
    std::memset(ptr(data,48),0xa5,48);std::memcpy(ptr(data,8),&epoch,8);
    bool okay=callGuest(local,{data,data+8})==1&&read32(data+8)==uint32_t(epoch)&&read32(data+12)==uint32_t(epoch>>32)
        &&callGuest(system,{data+8,data+16})==1;
    const uint16_t expected[]={1970,1,4,1,0,0,1,234};
    okay=okay&&!std::memcmp(ptr(data+16,16),expected,16)&&read32(data+32)==0xa5a5a5a5u;
    okay=okay&&callGuest(local,{data,data})==0;
    uint64_t invalid=0x8000000000000000ull;std::memcpy(ptr(data,8),&invalid,8);
    okay=okay&&callGuest(system,{data,data+16})==0;
    heaps->free(GuestHeaps::process,data);
    if(!okay)throw GuestStop("Guest file-time conversion self-check failed");
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Guest UTC FILETIME conversions passed: epoch, milliseconds, guards and invalid input");
}
void testGuestCriticalSections(){
    auto imported=[&](const std::string& name){for(uint32_t i=0;i<imports.size();++i)if(imports[i].name=="kernel32.dll!"+name)return importBase+i*16;return 0u;};
    uint32_t initialize=imported("InitializeCriticalSection"),enter=imported("EnterCriticalSection"),leave=imported("LeaveCriticalSection"),remove=imported("DeleteCriticalSection");
    if(!initialize||!enter||!leave||!remove){NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Guest critical-section self-check skipped: imports missing");return;}
    uint32_t data=allocate(32);std::memset(ptr(data,32),0xa5,32);
    callGuest(initialize,{data});callGuest(enter,{data});callGuest(enter,{data});
    bool okay=read32(data+8)==2&&read32(data+12)==guestThreadId&&read32(data+24)==0xa5a5a5a5u;
    callGuest(remove,{data});okay=okay&&criticalSections.count(data)&&pendingCriticalDeletes.count(data);
    callGuest(leave,{data});okay=okay&&read32(data+8)==1&&criticalSections.count(data);
    callGuest(leave,{data});okay=okay&&!criticalSections.count(data)&&!pendingCriticalDeletes.count(data)&&read32(data+8)==0;
    callGuest(initialize,{data});callGuest(remove,{data});okay=okay&&!criticalSections.count(data);
    heaps->free(GuestHeaps::process,data);
    if(!okay)throw GuestStop("Guest critical-section retirement self-check failed");
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Guest critical sections passed recursion, owner, guards, deferred retirement and reinitialization");
}
} // namespace

#ifdef NFS_SERVER_DLL
extern "C" const recomp_dispatch_entry_t server_recomp_dispatch_table[];
extern "C" const uint32_t server_recomp_dispatch_count;
#endif
// d3dx9_26.dll lifted at 0x00B00000 (src/recomp/gen_d3dx, run_lift.py --prefix d3dx_).
extern "C" const recomp_dispatch_entry_t d3dx_recomp_dispatch_table[];
extern "C" const uint32_t d3dx_recomp_dispatch_count;
namespace {
// Every indirect call and virtual method resolves its target here, so use an
// open-addressing table (built once, read-only afterwards) instead of a binary
// search over ~28k entries with a cache miss per step.
struct DispatchHash {
    static constexpr uint32_t slots=1u<<17;
    std::unique_ptr<uint32_t[]> keys{new uint32_t[slots]()};
    std::unique_ptr<recomp_func_t[]> funcs{new recomp_func_t[slots]()};
    static uint32_t slot(uint32_t va){return (va*0x9e3779b1u)>>15;}
    void add(const recomp_dispatch_entry_t* table,uint32_t count){
        for(uint32_t i=0;i<count;++i){
            uint32_t va=table[i].address,s=slot(va);
            if(va-0x7c000000u<0x04000000u)throw GuestStop("Lifted function overlaps reserved native dispatch stubs");
            while(keys[s])s=(s+1)&(slots-1);
            keys[s]=va;funcs[s]=table[i].func;
        }
    }
    DispatchHash(){
        static_assert(slots>2*(41262+9868),"dispatch hash load factor");  // speed.exe + d3dx9_26
        add(recomp_dispatch_table,recomp_dispatch_count);
        add(d3dx_recomp_dispatch_table,d3dx_recomp_dispatch_count);
#ifdef NFS_SERVER_DLL
        add(server_recomp_dispatch_table,server_recomp_dispatch_count);
#endif
        uint32_t used=0;for(uint32_t i=0;i<slots;++i)used+=keys[i]!=0;
        if(used>slots/2)throw GuestStop("Dispatch hash over half full: "+std::to_string(used));
    }
    recomp_func_t find(uint32_t va)const{
        if(!va)return nullptr;
        for(uint32_t s=slot(va);keys[s];s=(s+1)&(slots-1))if(keys[s]==va)return funcs[s];
        return nullptr;
    }
};
}
extern "C" recomp_func_t recomp_lookup(uint32_t va) {
    // Sound/input/D3D COM and import stubs resolve in recomp_lookup_import.
    // Avoid an always-failing hash probe on every native method call. The
    // table constructor checks that no lifted module occupies this range.
    if(va-0x7c000000u<0x04000000u)return nullptr;
    static const DispatchHash hash;
    return hash.find(va);
}
extern "C" recomp_func_t nfs_abk_lookup(uint32_t va);  // src/runtime/nfs_abk.h
extern "C" int nfs_guest_readable(uint32_t va,uint32_t n){return memory&&memory->readable(va,n);}
#if defined(__ANDROID__) || defined(NFS_D3D9_BACKEND)
// Native ID3DXEffect (d3dx_bridge.inc) instead of the translated d3dx9_26 one.
// /sdcard/nfsmw/fx_translated switches back to the translated code (A/B tests).
bool nativeEffects(){static const bool enabled=access("/sdcard/nfsmw/fx_translated",F_OK)!=0;return enabled;}
#include "d3dx_selftest.inc"
// D3DXCreateEffectFromResourceA(device, module, resource, defines, include, flags, pool, effect, errors)
void createEffectFromResource(){
    uint32_t handle=locateResource(arg(1),arg(2),10,0x409);   // RT_RCDATA, as d3dx9 looks it up
    auto found=handle?resourceHandles.find(handle):resourceHandles.end();
    if(found==resourceHandles.end()){
        NFS_RUNTIME_LOG(ANDROID_LOG_ERROR,"NFSMW","D3DX effect resource %08x not found",arg(2));
        if(arg(7))write32(arg(7),0);if(arg(8))write32(arg(8),0);ret(0x80004005u,9);return;}
    if(fxSelftestEnabled()){uint32_t a0=arg(0),a1=arg(1),a2=arg(2),a5=arg(5);uint32_t esp=g_esp;
        fxSelftest(a0,a1,a2,a5,found->second.address,found->second.size);g_esp=esp;}
    ret(createGuestD3DXEffect(arg(0),found->second.address,found->second.size,arg(5),arg(6),arg(7),arg(8)),9);
}
void createEffectPool(){ret(createGuestD3DXEffectPool(arg(0)),1);}
#endif
extern "C" recomp_func_t recomp_lookup_manual(uint32_t va) {
#if defined(__ANDROID__) || defined(NFS_D3D9_BACKEND)
    if((va==0x00BE8626u||va==0x00BE74E0u)&&nativeEffects()&&!fxSelftestBypass)return va==0x00BE8626u?createEffectFromResource:createEffectPool;
#endif
    if(crtSortTestActive&&va==crtSortTestAddress)return crtQsort;
    if(crtSortTestActive&&va==crtCompareTestAddress)return crtCompareTest;
    if(timerTestActive&&va==timerTestAddress)return timerTestCallback;
    // Routines of EA's sound banks run from the heap: their lifted copies (nfs_abk.h).
    if((va>=GuestHeaps::firstArena&&va<GuestHeaps::firstArenaEnd)||(va>=GuestHeaps::secondArena&&va-GuestHeaps::secondArena<GuestHeaps::secondArenaSize))
        if(recomp_func_t fn=nfs_abk_lookup(va))return fn;
    return nfs_override_lookup(va);
}
extern "C" recomp_func_t recomp_lookup_import(uint32_t va) {
    checkGuestProgress();
    if(va>=soundMethodBase+0x1000&&va<soundMethodBase+0x3000&&!(va%16)){soundToken=va;return soundDispatch;}
    if(va>=inputMethodBase+0x1000&&va<inputMethodBase+0x6000&&!(va%16)){inputToken=va;return inputDispatch;}  // kinds 1-5: DirectInput, keyboard, mouse, gamepad
#if defined(__ANDROID__) || defined(NFS_D3D9_BACKEND)
    if(va>=0x7e001000u&&va<0x7e010000u&&!(va%16)){d3dToken=va;return d3dDispatch;}
    if(va>=0x7d801000u&&va<0x7d803000u&&!(va%16)){d3dToken=va;return d3dDispatch;}   // native D3DX effects
#endif
    if (va<importBase || (va-importBase)%16) return nullptr;
    uint32_t index=(va-importBase)/16;
    if (index>=imports.size()) return nullptr;
    lastImport=va;
    if(++imports[index].calls<=3)
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Guest import %s from %08x",imports[index].name.c_str(),g_cur_func);
    return imports[index].function;
}
extern "C" void recomp_unresolved(const char* kind,uint32_t va,uint32_t from) {
    NFS_RUNTIME_LOG(ANDROID_LOG_ERROR,"NFSMW","Unresolved %s %08x from %08x: eax=%08x ebx=%08x ecx=%08x edx=%08x esi=%08x edi=%08x esp=%08x",
        kind,va,from,g_eax,g_ebx,g_ecx,g_edx,g_esi,g_edi,g_esp);
    if(from==0x00826749u&&memory->readable(g_edi,24))
        NFS_RUNTIME_LOG(ANDROID_LOG_ERROR,"NFSMW","Callback descriptor: %08x %08x %08x %08x %08x %08x",
            read32(g_edi),read32(g_edi+4),read32(g_edi+8),read32(g_edi+12),read32(g_edi+16),read32(g_edi+20));
    throw GuestStop(std::string(kind)+" unresolved "+hex(va)+" from "+hex(from));
}
extern "C" void recomp_unimpl(uint32_t va,const char* what) {
    throw GuestStop("Instruction unsupported at "+hex(va)+": "+what);
}
extern "C" void recomp_dump_trace(const char*) {}
// (NFSU2 rewrites its six-resolution menu here and intercepts the selector; Speed.exe's
// resolution menu is not mapped yet, so the game keeps its own modes and DXVK scales.)

std::string connectGuestRuntime(const char* executable) {
    stayOnPerformanceCores(true);  // the guest main thread
    std::unique_lock<MachineMutex> guard(machine);machineLease=&guard;
    if (memory) return "Runtime guest ya inicializado";
    State original; original.save();
    try {
        stopRequested=false;
        // Interactive Android sessions stop through lifecycle cancellation.
#ifdef __ANDROID__
        bootDeadline=std::chrono::steady_clock::time_point::max();
#else
        bootDeadline=std::chrono::steady_clock::now()+std::chrono::minutes(5);
#endif
        recomp_yield_hook=checkGuestProgressBackEdge;
        memory=std::make_unique<GuestMemory>();
        hostGameRoot=std::string(executable); hostGameRoot=hostGameRoot.substr(0,hostGameRoot.find_last_of('/'));
        g_mem_base=reinterpret_cast<ptrdiff_t>(memory->base());
        testGuestHeaps(*memory);
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Guest heaps passed ownership, realloc preservation, zero tail, in-place failure and reuse checks");
        heaps=std::make_unique<GuestHeaps>(*memory);
#if defined(__ANDROID__) || defined(NFS_D3D9_BACKEND)
        configureD3D9Bridge(memory->base(),allocate,freeD3DGuest);
#endif
        loadImage(executable);
        guestImageLoaded=true;
        nfs_frontend_cursor_units(1);  // touch hands out the cursor in front-end units
        if(guestWidescreen){
            nfs_widescreen_init(hostGameRoot.c_str());
            // Landscape surface: the long side over the short one.
            float longSide=float(std::max(displayWidth.load(),displayHeight.load())),shortSide=float(std::min(displayWidth.load(),displayHeight.load()));
            float aspect=shortSide>0?longSide/shortSide:16.f/9.f;
            nfs_widescreen_set_display_aspect(aspect);
            NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Wide display aspect %.3f; proportional HUD and original camera retained",aspect);
        }else NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Widescreen disabled: original 4:3 geometry");
        memory->commit(stackBase,stackSize); memory->commit(tib,0x1000);
        State fresh; fresh.esp=stackBase+stackSize-64; fresh.fs=tib; fresh.load();
        write32(tib,0xffffffff); write32(tib+4,stackBase+stackSize); write32(tib+8,stackBase); write32(tib+0x18,tib);
        testGuestScheduling();
        testGuestInput();
        testGuestSoundCaps();
        testGuestTimers();
        testGuestFileTime();
        testGuestCriticalSections();
        testGuestQsort();
        testGuestNetwork();
        testGuestThreadTermination();
        // Restore a clean CPU state before executing the real CRT entry.
        fresh.load();
        bindDeferredModuleImports();
        fresh.load();
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Entering actual lifted CRT entry %08x",entry);
        uint32_t result=callGuest(entry,{});
        joinGuestThreads(guard);machineLease=nullptr;shutdownGuestSound();
#if defined(__ANDROID__) || defined(NFS_D3D9_BACKEND)
        shutdownD3D9Bridge();
#endif
        original.load();
        return "Entrada guest terminada: "+std::to_string(result);
    } catch (const std::exception& e) {
        NFS_RUNTIME_LOG(ANDROID_LOG_WARN,"NFSMW","Guest integration boundary: %s",e.what());
        joinGuestThreads(guard);machineLease=nullptr;shutdownGuestSound();
#if defined(__ANDROID__) || defined(NFS_D3D9_BACKEND)
        shutdownD3D9Bridge();
#endif
        original.load();
        return std::string("Arranque guest detenido: ")+e.what();
    }
}
void requestGuestRuntimeStop() {stopRequested=true;}
unsigned guestPresentedFrames(){return presentedFrames.load(std::memory_order_relaxed);}
unsigned guestFrameIntervals(uint32_t* out,unsigned capacity){
    uint32_t next=frameIntervalNext.load(std::memory_order_relaxed);
    unsigned count=std::min<unsigned>({capacity,unsigned(frameIntervals.size()),next});
    for(unsigned i=0;i<count;++i)out[i]=frameIntervals[(next-count+i)%frameIntervals.size()].load(std::memory_order_relaxed);
    return count;
}
void setGuestGpuTurbo(bool automatic){gpuTurbo.enabled=automatic;}
void setGuestPaused(bool paused) {
    // The AAudio stream keeps pulling from looping voices while the guest is
    // paused: in the background the last mixed sound repeated until the app
    // closed. Pause the output with the guest and restart it on resume.
    bool previous=guestPaused.exchange(paused);
    if(paused)gpuTurbo.release();   // the KGSL property is device-wide and outlives the app
    std::lock_guard<std::mutex> soundLock(soundStreamMutex);
    if(previous!=paused&&soundStream){
        aaudio_result_t status=paused?AAudioStream_requestPause(soundStream):AAudioStream_requestStart(soundStream);
        if(status!=AAUDIO_OK)NFS_RUNTIME_LOG(ANDROID_LOG_WARN,"NFS","Audio %s failed: %d",paused?"pause":"resume",int(status));
    }
}
bool guestDrivingControls() {return inputDrivingMode.load();}
bool guestPostRaceMenu() {return inputPostRaceMenu.load();}
bool guestRaceIntro() {return inputRaceIntro.load();}
// The window procedure (0x6DB6C0) hands WM_CHAR to 0x5A95F0, which types into the frontend text field
// object 0x91D4B0 (0x5A3790) only while its byte +0x410 (0x91D8C0) and dword +0x414 (0x91D8C4) are set.
bool guestQuitRequested(){return guestQuit.load();}
bool guestTextFieldActive() {
    if(!guestImageLoaded.load())return false;
    bool active=(read32(0x0091D8C0u)&0xffu)!=0&&read32(0x0091D8C4u)!=0;static bool last=false;
    if(active!=last){last=active;__android_log_print(ANDROID_LOG_INFO,"NFSMW","Game text field %s",active?"active":"closed");}
    return active;
}
std::mutex guestNoticeMutex;std::string guestNotice;
void postGuestNotice(const std::string& text){std::lock_guard<std::mutex> lock(guestNoticeMutex);guestNotice=text;}
std::string takeGuestNotice(){std::lock_guard<std::mutex> lock(guestNoticeMutex);std::string text;text.swap(guestNotice);return text;}
void setGuestPad(const float axes[6],uint32_t buttons,int hatX,int hatY){
    std::lock_guard<std::mutex> lock(inputMutex);
    for(unsigned i=0;i<6;++i)inputPad.axis[i]=std::max(-1.f,std::min(1.f,axes[i]));
    inputPad.buttons=buttons;inputPad.hatX=hatX;inputPad.hatY=hatY;
}
void setGuestPadConnected(bool connected){
    std::lock_guard<std::mutex> lock(inputMutex);
    if(connected!=inputPadConnected)NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Gamepad %s",connected?"connected":"disconnected");
    inputPadConnected=connected;if(!connected)inputPad=InputPad{};
}
bool guestGamepadInUse(){return inputPadAcquired.load()>0;}
void guestRumble(float& strong,float& weak){ffRumbleLevels(strong,weak);}
// The player car for the pad effects. Addresses from muki01's NFS_Most_Wanted_Telemetry_Dashboard (MIT, for
// speed.exe 1.3, the build this port runs): the speedometer's speed in mph as a float at 0x914654, and the
// engine RPM and the gear behind pointer chains from 0x90D670 (gear 0 reverse, 1 neutral, 2.. first, as in
// NFSU2). The chains run through heap objects, so every link is checked before it is followed; a broken one
// reads as "no car". Throttle is the gas key the game gets (pad and touch both press it); slip and surface
// are not located yet. Only while driving (GameFlow state 6).
namespace car_state {
bool chain(uint32_t base,std::initializer_list<uint32_t> offsets,uint32_t& at){
    if(!memory->readable(base,4))return false;
    uint32_t a=read32(base);const uint32_t* o=offsets.begin();
    for(size_t i=0;i+1<offsets.size();++i){if(!a||!memory->readable(a+o[i],4))return false;a=read32(a+o[i]);}
    at=a+o[offsets.size()-1];return a&&memory->readable(at,4);
}
float floatAt(uint32_t va){uint32_t w=read32(va);float f;std::memcpy(&f,&w,4);return std::isfinite(f)?f:0.f;}
}
void guestCarState(float out[6]){
    for(int i=0;i<6;++i)out[i]=0;out[1]=-1;
    if(!memory||!inputDrivingMode.load()||!memory->readable(0x925E90u,4)||read32(0x925E90u)!=6)return;
    out[0]=std::fabs(car_state::floatAt(0x914654u))*0.44704f;   // mph to m/s
    uint32_t at;
    if(car_state::chain(0x90D670u,{0x68,0x4,0x8,0x10,0x84},at)){uint32_t g=read32(at);if(g<=8)out[1]=float(g);}
    if(car_state::chain(0x90D670u,{0x4,0x4,0x6C,0x12C},at)){float r=std::fabs(car_state::floatAt(at));if(r<20000.f)out[2]=r;}
    {std::lock_guard<std::mutex> lock(inputMutex);out[3]=inputKeys[0xc8]?1.f:0.f;}
    static unsigned logged=0;unsigned frame=guestPresentedFrames();
    if(frame-logged>=120){logged=frame;
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Car state: %.1f km/h gear %d rpm %.0f gas %.0f",out[0]*3.6f,int(out[1]),out[2],out[3]);}
}
// The race HUD type the game last set up (hook 0x6E99C0): 2, 5 and 6 are the drag HUDs.
std::atomic<uint32_t> raceHudType{0};
extern "C" void nfs_race_hud(uint32_t type){
    if(raceHudType.exchange(type)!=type)NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Race HUD type %u",type);
}
// Whether the gear shifter matters: the player's transmission, a byte at +0x91 of the profile behind
// [0x91CF90]+0x10 (the race options write it: TRANSMISSION_AUTO 0, TRANSMISSION_MANUAL 1, at 0x7AE6E1 and
// 0x7AE751), and drags shift by hand whatever it says. 1 manual or drag, 0 automatic, -1 not readable.
int guestManualGears(){
    if(!memory||!guestImageLoaded.load())return -1;
    uint32_t type=raceHudType.load();
    if(inputDrivingMode.load()&&(type==2||type==5||type==6))return 1;
    if(!memory->readable(0x0091CF90u,4))return -1;
    uint32_t db=read32(0x0091CF90u);
    if(!db||!memory->readable(db+0x10u,4))return -1;
    uint32_t profile=read32(db+0x10u);
    if(!profile||!memory->readable(profile+0x90u,4))return -1;
    int manual=(read32(profile+0x90u)>>8&0xffu)==1;
    static int last=-2;if(manual!=last){last=manual;NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Transmission %s",manual?"manual":"automatic");}
    return manual;
}
bool guestSmsEnvelopeShown(){return false;}
std::string guestGameRoot(){return {};}
void setGuestDisplaySize(unsigned width,unsigned height){displayWidth=width;displayHeight=height;}
// Window size from the activity's content rect (unaffected by the buffer size DXVK sets).
// A different shape while the game runs (foldable opened or closed) makes it re-apply its mode.
void noteGuestWindowSize(unsigned width,unsigned height){
    if(width<320||height<240)return;
    static unsigned lastW=0,lastH=0;
    unsigned w=std::max(width,height),h=std::min(width,height);
    // Only a real change of shape (fold 2.33 <-> unfold ~1.1), not system bars coming and going.
    float ratio=float(w)/float(h),last=lastW?float(lastW)/float(lastH):ratio;
    bool changed=lastW&&(ratio>last*1.1f||ratio<last/1.1f);
    if(w==lastW&&h==lastH)return;
    lastW=w;lastH=h;nfs_widescreen_set_display_size(w,h);
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Window %ux%u",w,h);
#if defined(__ANDROID__) || defined(NFS_D3D9_BACKEND)
    if(changed&&memory)requestD3D9Reset();
#endif
}
extern "C" uint32_t nfs_guest_alloc(uint32_t bytes){try{return allocate(bytes);}catch(...){return 0;}}
void setGuestResolution(unsigned width,unsigned height){
    std::lock_guard<MachineMutex> lock(machine);if(memory)return;
    if(width<320||height<240||width>8192||height>8192){renderWidth=renderHeight=0;return;}
    renderWidth=width;renderHeight=height;
    nfs_widescreen_set_resolution(width,height);
#if defined(__ANDROID__) || defined(NFS_D3D9_BACKEND)
    setD3D9RenderSize(width,height);
#endif
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Selected render resolution %ux%u",width,height);
}
void setGuestFrameLimit(unsigned framesPerSecond){
    frameLimit=(framesPerSecond>=30&&framesPerSecond<=240)?framesPerSecond:0;
    // The game paces itself to 1/60 s; let it run at the cap (uncapped: the 120 Hz display).
    nfs_widescreen_set_frame_rate(frameLimit.load()?frameLimit.load():120);
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Android frame limit %u FPS (0 means uncapped)",frameLimit.load());
}
// The movie player's update (0x542C50) runs every frame while its state is 5 (playing); the hook
// at 0x542C6E, after its decoder step (0x525F70), reports each such frame. A movie that ends on
// its own gets state 0 there, so a skip writes the same 0 and the game closes the movie itself.
static std::atomic<int64_t> movieSeenAt{0},movieSkipAt{0};
static std::atomic<bool> movieSkipPending{false};
static int64_t movieClockMs(){return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
bool requestGuestMovieSkip(){
    int64_t now=movieClockMs();
    if(now-movieSeenAt.load()>250)return false;   // no movie frame lately: the press belongs to the game
    movieSkipAt=now;
    if(!movieSkipPending.exchange(true))NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Movie skip requested");
    return true;
}
// A request left over from a movie that ended on its own does not skip the next one.
extern "C" int nfs_movie_skip_take(void){
    int64_t now=movieClockMs();movieSeenAt=now;
    if(!movieSkipPending.exchange(false)||now-movieSkipAt.load()>500)return 0;
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Movie skipped");
    return 1;
}
// A click in the menus (hook 0x5B0A69, widescreen.c). The game scrolls on a click on a scroll arrow
// without the sound its pad and keys play, so a tap on one presses the arrow key instead (DIK_LEFT 0xCB,
// DIK_RIGHT 0xCD, released 80 ms later) and the click is dropped (returns 1). Arrows by the hash of
// their front-end object; every click is logged to learn them.
extern "C" int nfs_fe_click(uint32_t message,uint32_t object,uint32_t package){
    // Hashes: the game's upper-case x33 name hash (0x5AF1C0); the main menu's two from taps (no name).
    static const std::vector<std::pair<uint32_t,unsigned>> arrows={
        {0x3df39a82u,0xcb},{0xfcd5b255u,0xcd},     // main menu carousel: left, right
        {0xd1cda594u,0xcb},{0x9345e4a7u,0xcd},     // LEFT_ARROW, RIGHT_ARROW (option screens)
        {0xcabc558fu,0xcb},{0x308ebb42u,0xcd},     // MOUSE ARROW LEFT1, RIGHT1 (controller options)
        {0xcabc5590u,0xcb},{0x308ebb43u,0xcd},     // MOUSE ARROW LEFT2, RIGHT2
        {0x444969fdu,0xc8},{0x444969feu,0xd0}};    // SCROLLBAR_ARROW_1, _2: up, down
    unsigned scan=0;for(auto [hash,key]:arrows)if(hash==object)scan=key;
    bool click=message==0x7eabca56u;
    if(click||scan)NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Menu mouse %08x on %08x (package %08x)%s",message,object,package,scan?(click?" -> arrow key":" dropped"):"");
    if(!scan)return 0;
    if(!click)return 1;
    // Something else may hold the key (it then reads as no change): release it first, so the game
    // gets a fresh press.
    bool held;{std::lock_guard<std::mutex> lock(inputMutex);held=inputKeys[scan]!=0;}
    if(held){NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Menu arrow key %02x was already held",scan);setGuestKey(scan,false);}
    setGuestKey(scan,true);
    std::thread([scan]{std::this_thread::sleep_for(std::chrono::milliseconds(80));setGuestKey(scan,false);}).detach();
    return 1;
}
void setGuestKey(unsigned scan,bool down){if(scan>=256)return;std::lock_guard<std::mutex> lock(inputMutex);if(bool(inputKeys[scan])==down)return;inputKeys[scan]=down?0x80:0;recordInputKey(scan,down);enqueueGuestKey(scan,down);}
void clearGuestInput(){std::lock_guard<std::mutex> lock(inputMutex);for(unsigned scan=0;scan<256;++scan)if(inputKeys[scan]){recordInputKey(scan,false);enqueueGuestKey(scan,false);}inputKeys.fill(0);inputMouseButtons.fill(0);inputMouseX=inputMouseY=inputMouseZ=0;touchButtons.clear();touchMoved=false;}
void setGuestPointer(float x,float y,int phase){
    guestPointerX=std::clamp(x,0.f,1.f);guestPointerY=std::clamp(y,0.f,1.f);
    {std::lock_guard<std::mutex> lock(inputMutex);touchMoved=true;if(phase!=1)touchButtons.push_back(phase==0?0x80:0);}
    enqueueGuestPointer(phase);
}
void typeGuestText(const std::vector<uint32_t>& characters){enqueueGuestText(characters);}
void setGuestOnlineServer(const std::string& host){std::lock_guard<MachineMutex> lock(machine);if(!memory&&!host.empty())onlineServer=host;}
void setGuestNetworkIdentity(uint64_t identity){
    std::lock_guard<MachineMutex> lock(machine);if(memory)return;
    for(unsigned i=0;i<6;++i)guestNetworkMac[i]=uint8_t(identity>>(8*i));
    guestNetworkMac[0]=(guestNetworkMac[0]&0xfcu)|2u; // locally administered, unicast
}
void setGuestWidescreen(bool enabled){std::lock_guard<MachineMutex> lock(machine);if(!memory)guestWidescreen=enabled;}
void setGuestLanguage(const char* language){
    std::lock_guard<MachineMutex> lock(machine);if(memory)return;
    for(const char* known:{"Spanish","English","French","German","Italian","Dutch","Swedish","Danish","Finnish","Polish","Korean","Chinese"})
        if(language&&std::strcmp(known,language)==0){guestLanguage=known;NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSMW","Selected guest language: %s",known);return;}
    guestLanguage="Spanish";
}
