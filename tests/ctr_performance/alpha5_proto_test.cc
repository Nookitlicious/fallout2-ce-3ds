#include <cassert>
#include <cstdio>
#include <random>
#include <strings.h>
#include "o3ds_party_snapshot.h"
#include "xfile.cc"
namespace fallout {
int compat_stricmp(const char* a, const char* b) { return strcasecmp(a,b); }
}
int main() {
    using namespace fallout;
    std::mt19937 rng(1234);
    for (int trial=0; trial<2000; ++trial) {
        unsigned char bytes[O3DS_CRITTER_PROTO_BYTES], encoded[O3DS_CRITTER_PROTO_BYTES];
        for (auto& b: bytes) b=static_cast<unsigned char>(rng());
        bytes[0]=1; bytes[1]=0; bytes[2]=0; bytes[3]=42;
        CritterProto p{};
        assert(o3dsDecodeCritter(0x100002a,bytes,sizeof(bytes),p));
        assert(p.pid==0x100002a);
        o3dsEncodeCritter(p,encoded);
        assert(memcmp(bytes,encoded,sizeof(bytes))==0);
        assert(!o3dsDecodeCritter(0x100002b,bytes,sizeof(bytes),p));
        assert(!o3dsDecodeCritter(0x100002a,bytes,sizeof(bytes)-1,p));
        assert(!o3dsDecodeCritter(0x100002a,nullptr,sizeof(bytes),p));
        O3dsPartySnapshots snapshots;
        assert(snapshots.remember(p.pid,"proto\\critters\\00000042.pro",bytes,sizeof(bytes),true));
        assert(snapshots.pendingPath(p.pid));
        assert(memcmp(snapshots.find(p.pid,snapshots.pendingPath(p.pid)),bytes,sizeof(bytes))==0);
        snapshots.markMaterialized(p.pid); assert(!snapshots.pendingPath(p.pid));
    }
    // Higher-priority archive may shadow the writable directory, but must
    // never be silently bypassed by a deferred in-memory read.
    char data[]="data", patch[]="patch000.dat", other[]="other", path[]="proto\\critters\\00000042.pro";
    DBaseEntry entry{}; entry.path=path;
    DBase db{}; db.entries=&entry; db.entriesLength=1;
    XBase loose{}; loose.path=data;
    XBase archive{}; archive.path=patch; archive.isDbase=true; archive.dbase=&db; archive.next=&loose;
    gXbaseHead=&archive;
    assert(xfileFirstLooseDirectory("data"));
    assert(!xfilePrimaryLoosePath(path,"data"));
    assert(xfilePrimaryLoosePath("proto\\critters\\00000043.pro","data"));
    XBase wrong{}; wrong.path=other; wrong.next=&archive; gXbaseHead=&wrong;
    assert(!xfileFirstLooseDirectory("data"));
    assert(!xfilePrimaryLoosePath(path,"data"));
    gXbaseHead=nullptr;
    puts("PASS: 2000 canonical proto round trips, invalid record rejection, deferred snapshots, archive priority");
}
