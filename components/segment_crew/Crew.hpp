#pragma once
#include "Segments.hpp"

namespace crew {
using scene::Point;
using scene::Face;
// All times are relative to second 50. Busy minutes may start three seconds early.
constexpr int boundary=10000, floorY=224, lead=3000;
constexpr int exchange=7000;
constexpr int firstExit=12000, exitGap=600, msPerPixel=8;
constexpr float vertical=1.57079633f, diagonal=-0.54f;

inline int distance(int x) { return x<0?-x:x; }
inline float ramp(int t,int start,int end) {
    if(t<=start) return 0;
    if(t>=end) return 1;
    float f=float(t-start)/(end-start);
    return f*f*(3-2*f);
}
inline int mix(int a,int b,float f) { return a+int((b-a)*f+(b>=a?0.5f:-0.5f)); }

struct Job {
    int slot, mate, edge, delay, lane;
    bool install;
    int base, arrival, passY;
    int leave, exitX;
    int clearAt() const { return leave+distance(exitX-base)*msPerPixel; }
    int departureX(int t) const {
        if(t<=leave) return base;
        if(t>=clearAt()) return exitX;
        return base+(exitX<0?-1:1)*((t-leave)/msPerPixel);
    }
    int digit() const { return slot/7; }
    int id() const { return slot%7; }
    bool upright() const { return id()!=scene::A && id()!=scene::G && id()!=scene::D; }
    Point center() const {
        constexpr int x[]={26,46,46,26,6,6,26};
        constexpr int y[]={71,94,136,159,136,94,115};
        return {scene::origins[digit()]+x[id()],y[id()]};
    }
    int ladderX() const { return base; }
    int pickup() const { return mate<0?boundary:(passY?5400:4000); }
    int latestArrival() const {
        if(passY) return install?4300:3300;
        if(mate>=0) return install?3800:1800;
        return install?7500:6900;
    }
    int walkX(int t) const {
        if(t<=delay) return edge;
        if(t>=arrival) return base;
        return edge+(base-edge)*(t-delay)/(arrival-delay);
    }
};

struct Plan {
    Face before, after;
    Job jobs[28];
    int count, pairs, additions, passes, first, finish;

    void placeLadders() {
        passes=0;
        for(int i=0;i<count;++i) {
            Job &a=jobs[i];
            if(a.install || a.mate<0) continue;
            Job &b=jobs[a.mate];
            auto p=a.center(), q=b.center();
            if(distance(p.x-q.x)>48 || distance(p.y-q.y)>48) continue;
            // Put the two ladders 24 pixels apart, within reach of both sockets.
            int mid=(p.x+q.x)/2;
            int dir=p.x<=q.x?1:-1;
            int ax=mid-12*dir, bx=mid+12*dir;
            if(mid<22 || mid>297) continue;
            bool free=true;
            for(int k=0;k<count;++k) if(jobs[k].passY &&
                (distance(jobs[k].base-ax)<18 || distance(jobs[k].base-bx)<18)) free=false;
            if(!free) continue;
            a.base=ax;
            b.base=bx;
            a.passY=b.passY=(p.y+q.y)/2;
            ++passes;
        }
        // Spread independent ladders within arm's reach of their segments.
        for(int i=0;i<count;++i) if(!jobs[i].passY) {
            int best=-1;
            for(int shift=-16;shift<=16;shift+=2) {
                int x=jobs[i].center().x+shift;
                if(x<10 || x>309) continue;
                int gap=22;
                for(int k=0;k<count;++k) if(k<i || jobs[k].passY) {
                    int d=distance(jobs[k].base-x);
                    if(d<gap) gap=d;
                }
                int score=gap*20-distance(distance(shift)-12);
                if(score>best) { best=score; jobs[i].base=x; }
            }
        }
    }

    void entrances(uint32_t seed) {
        first=count>5?-lead:0;
        // Reserve paths for the earliest pickups first. Compare both doors
        // and sample walking paths to penalize crossings and trailing too closely.
        int order[28];
        for(int i=0;i<count;++i) {
            int n=i;
            while(n && jobs[order[n-1]].latestArrival()>jobs[i].latestArrival()) {
                order[n]=order[n-1];
                --n;
            }
            order[n]=i;
        }
        for(int n=0;n<count;++n) {
            Job &j=jobs[order[n]];
            int best=100000000;
            Job choice=j;
            for(int door=0;door<2;++door) {
                Job trial=j;
                trial.edge=door?355:-35;
                int walk=400+8*distance(trial.edge-j.base);
                int available=j.latestArrival()-first;
                if(walk>available) walk=available;
                for(int t=first;t+walk<=j.latestArrival();t+=200) {
                    trial.delay=t;
                    trial.arrival=t+walk;
                    seed=1664525u*seed+1013904223u;
                    int cost=int(seed>>24)+(trial.edge==j.edge?0:90);
                    int ideal=first+n*650;
                    if(ideal>j.latestArrival()-walk) ideal=j.latestArrival()-walk;
                    cost+=distance(t-ideal)/4;
                    for(int k=0;k<n;++k) {
                        const Job &other=jobs[order[k]];
                        int gap=distance(other.delay-t);
                        if(other.edge==trial.edge && gap<600) cost+=10000;
                        else if(gap<400) cost+=500;
                        for(int ms=t;ms<trial.arrival+400;ms+=100) {
                            if(ms<other.delay || ms>other.arrival+500) continue;
                            int dx=distance(trial.walkX(ms)-other.walkX(ms));
                            if(dx<20) cost+=(20-dx)*15;
                        }
                    }
                    if(cost<best) { best=cost; choice=trial; }
                }
            }
            j=choice;
        }
    }

    void departures() {
        // Two outward queues. Release the closest worker first on each side,
        // breaking ties by job index. Equal speeds preserve the gap.
        finish=firstExit;
        bool both=false;
        for(int i=0;i<count;++i) {
            jobs[i].exitX=jobs[i].base<160?-35:355;
            if(jobs[i].exitX!=jobs[0].exitX) both=true;
        }
        for(int i=0;i<count;++i) {
            Job &j=jobs[i];
            int ahead=0;
            for(int k=0;k<count;++k) {
                const Job &other=jobs[k];
                if(other.exitX!=j.exitX) continue;
                if(other.base==j.base ? k<i :
                   distance(other.base-j.exitX)<distance(j.base-j.exitX)) ++ahead;
            }
            int offset=both && j.exitX>0 ? exitGap/2 : 0;
            j.leave=firstExit+offset+ahead*exitGap;
            if(j.clearAt()>finish) finish=j.clearAt();
        }
    }

    void make(Face from,Face to,uint32_t seed) {
        before=from;
        after=to;
        count=pairs=additions=0;
        for(int d=0;d<4;++d) {
            auto change=scene::diff(from.digits[d],to.digits[d]);
            for(int i=0;i<7;++i) {
                if(!((change.removed|change.added)&(1<<i))) continue;
                seed=1664525u*seed+1013904223u;
                bool install=change.added&(1<<i);
                additions+=install;
                jobs[count]={7*d+i,-1,(seed>>31)?355:-35,0,count%3,install,0,0,0,0,0};
                ++count;
            }
        }
        for(;;) {
            int best=1000000, a=-1,b=-1;
            for(int i=0;i<count;++i) if(!jobs[i].install && jobs[i].mate<0)
                for(int j=0;j<count;++j) if(jobs[j].install && jobs[j].mate<0) {
                    auto p=jobs[i].center(), q=jobs[j].center();
                    int x=p.x-q.x, y=p.y-q.y;
                    int cost=x*x+y*y;
                    if(cost<best) { best=cost; a=i; b=j; }
                }
            if(a<0) break;
            jobs[a].mate=b;
            jobs[b].mate=a;
            jobs[b].lane=jobs[a].lane;
            ++pairs;
        }
        placeLadders();
        entrances(seed);
        departures();
    }

    Face stationary(int t) const {
        Face face=before;
        for(int i=0;i<count;++i) {
            auto &j=jobs[i];
            auto &mask=face.digits[j.digit()];
            if(j.install && t>=boundary) mask|=1<<j.id();
            if(!j.install && t>=j.pickup()) mask&=~(1<<j.id());
        }
        return face;
    }
};

struct Pose {
    int x, feet, ladder, ground, direction, step;
    bool carrying;
    Point load;
    float angle;
    int reach;
};

inline Pose pose(const Plan &plan,int index,int t) {
    const Job &j=plan.jobs[index];
    const auto pin=j.center();
    const int base=j.base, ground=floorY-j.lane*6;
    const bool paired=j.mate>=0, high=j.passY!=0;
    const int side=j.edge<0?1:-1;
    const int climbStart=paired && !high && j.install ? 8000 : j.arrival+400;
    const int climbEnd=climbStart+1500;
    const int descent=!j.install&&paired?(high?7700:4600):10500;
    float height=ramp(t,climbStart,climbEnd)-ramp(t,descent,descent+1400);
    int x=j.walkX(t);
    int workY=pin.y;
    if(high) {
        float pass=j.install?1-ramp(t,7450,9000):ramp(t,5900,6600);
        workY=mix(pin.y,j.passY,pass);
    }
    int feet=mix(ground,workY+18,height);
    int direction=t<climbStart?side:(pin.x>base?1:-1);
    int grip=side*6, reach=0;
    float hand=0;
    if(paired) {
        int other=plan.jobs[j.mate].base;
        int toward=other>base?1:(other<base?-1:(j.install?-1:1));
        if(high) {
            hand=ramp(t,6150,6800)-ramp(t,7200,7900);
            if(hand>0) direction=toward;
            reach=mix(0,5*toward,hand);
            grip=mix(6*toward,12*toward,hand);
        } else {
            int meet=(base+other)/2;
            float travel=j.install?ramp(t,3900,7000):ramp(t,6000,7000);
            travel-=ramp(t,7000,8000);
            if(travel>0) {
                x=mix(base,meet-10*toward,travel);
                direction=t<7000?toward:-toward;
            }
            grip=mix(6*toward,10*toward,travel);
        }
    }
    if(t>=j.leave) {
        direction=j.exitX<0?-1:1;
        x=j.departureX(t);
    }
    bool carrying=j.install ? ((!paired || t>=exchange) && t<boundary) :
                              (t>=j.pickup() && (!paired || t<exchange));
    float lock=j.install?ramp(t,9300,boundary):1-ramp(t,j.pickup(),j.pickup()+600);
    Point load={mix(x+grip,pin.x,lock),mix(feet-18,pin.y,lock)};
    float angle=diagonal*(1-hand)*(1-lock)+lock*(j.upright()?-vertical:0);
    int tip=(high && j.passY<pin.y?j.passY:pin.y)-13;
    float ladder=ramp(t,climbStart-400,climbStart)-ramp(t,descent+1400,descent+1900);
    bool moving=(t>j.delay && t<j.arrival) || (height>0 && height<1)
        || (paired && !high && t>(j.install?3900:6000) && t<8000)
        || (high && (j.install?(t>7450 && t<9000):(t>5900 && t<6600))) || (t>j.leave && t<j.clearAt());
    int step=moving?(((t-j.delay)/165)%2?1:-1):0;
    return {x,feet,mix(ground,tip,ladder),ground,direction,step,carrying,load,angle,reach};
}
}
