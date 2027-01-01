#!/bin/bash
# Produce the comparison from raw per-frame data using stock macOS tools.
set -euo pipefail
export LC_ALL=C
[[ $# -eq 1 ]] || { echo "Usage: $0 raw.csv" >&2; exit 2; }

# Pair by logical frame instead of arrival order. Carry full precision through
# the numeric sort, including values summed from independent timing columns.
base=7
current=8
awk -F, -v base="$base" -v current="$current" '
function gpuFrame(k,p,r,x) {
    printf "%.9f %s %d gpu %d\n",x,k,p,r
    if (x>peak[k,p,r]) peak[k,p,r]=x
    if (x>peak["all",p,r]) peak["all",p,r]=x
}
function fail(reason,line) {
    print "Invalid benchmark CSV at line " (line ? line : NR) ": " reason > "/dev/stderr"
    invalid=1
    print -1
    exit 1
}
{ sub(/\r$/, "") }
NR == 1 {
    if ($0 != "phase,run,workload,gesture,tick,time_ms,input_us,sync_us,wall_us,tile_bytes,vertex_bytes,text_nodes,changed,total,gpu_us,visited,reused,rebuilt")
        fail("unexpected header")
    next
}
{
    if (NF!=18 || $1 !~ /^[1-9][0-9]*$/ || ($1!=base && $1!=current) ||
        $2 !~ /^[1-9][0-9]*$/ || $2+0>1000 || $3 !~ /^(fan|dial|sync)$/)
        fail("unexpected phase, run, workload or field count")
    for (i=4; i<=18; ++i) {
        if ((i>=6 && i<=9) || i==15) {
            if ($i !~ /^[0-9]+([.][0-9]+)?$/) fail("invalid time")
        } else if ($i !~ /^(0|[1-9][0-9]*)$/) fail("invalid count")
    }
    if ($4+0>=1000) fail("unexpected gesture number")
    if ($2+0>runs) runs=$2+0
    if ($4+1>gestures) gestures=$4+1
    group=$2 "/" $3 "/" $4
    id=group "/" $5
    if (seen[$1,id]++) fail("duplicate frame " id)
    if ($5+0>=($3=="fan" ? 10 : 12)) fail("unexpected tick " id)
    if ($6+0!=sprintf("%.3f",$5*1000/60)+0) fail("unexpected animation time for " id)
    if ($15+0<=0) fail("missing GPU time for " id)
    if (id in pending) {
        ticks[group]++
        other=($1==base ? current : base)
        gpuFrame($3,$1,$2,$15+0)
        gpuFrame($3,other,$2,gpu[id])
        gpuSum[group,other]+=gpu[id]
        gpuSum[group,$1]+=$15
        delete pending[id]
        delete gpu[id]
    } else {
        pending[id]=NR
        gpu[id]=$15+0
    }
    print $7, $3, $1, "input", $2, $10, $11, $12, $13, $16, $17, $18
    print $8, $3, $1, "sync"
    print $9, $3, $1, "wall"
    printf "%.9f %s %d cpu %d %d\n",$7+$8,$3,$1,$2,$5
}
END {
    if (invalid) exit 1
    for (id in pending) fail("unpaired run/workload/gesture/tick " id,pending[id])
    for (group in ticks) {
        split(group,part,"/")
        if (ticks[group]!=(part[2]=="fan" ? 10 : 12)) fail("incomplete gesture " group)
        groups++
        for (p=base;p<=current;p++) printf "%.9f %s %d gesture\n",gpuSum[group,p],part[2],p
    }
    # Runs are one-based and gestures zero-based. With unique, complete
    # groups, the full product also rules out gaps in either numbering.
    if (!runs || runs%2 || gestures%2 || groups!=runs*3*gestures)
        fail("expected complete, even counts of runs and gestures for all three controls")
    # Emit one peak per run so the numeric sort also orders the run maxima.
    for (key in peak) {
        split(key,part,SUBSEP)
        printf "%.9f %s %d peak %d\n",peak[key],part[1],part[2],part[3]
    }
}
' "$1" | sort -n | awk -v base="$base" -v current="$current" '
function record(k,p,f,x,    i) {
    i=++n[k,p,f]
    data[k,p,f,i]=x
}
# Per-run percentiles are available after reading the sorted frame stream.
# Insert these few values in order for the median, using portable awk.
function insertP99(k,p,x,    i) {
    i=++n[k,p,"runP99"]
    while (i>1 && data[k,p,"runP99",i-1]>x) {
        data[k,p,"runP99",i]=data[k,p,"runP99",i-1]
        i--
    }
    data[k,p,"runP99",i]=x
}
function stat(k,p,f,q,    size) {
    size=n[k,p,f]
    if (!size) return -1
    if (!q) return (data[k,p,f,int((size+1)/2)]+data[k,p,f,int((size+2)/2)])/2
    return data[k,p,f,int((q*size+99)/100)]
}
# The sorted CPU stream has nine decimal places. A midpoint can need
# one more. Normalize at that precision so binary roundoff cannot win a tie.
function lowerMedian(k,f,    a,b) {
    a=sprintf("%.10f",stat(k,base,f))+0
    b=sprintf("%.10f",stat(k,current,f))+0
    return b<a
}
function change(k,f,q,    a,b) {
    a=stat(k,base,f,q); b=stat(k,current,f,q)
    if (a<=0 || b<0) return "n/a"
    return sprintf("%+.1f%%",100*(b-a)/a)
}
function pair(k,f,q,    a,b) {
    a=stat(k,base,f,q); b=stat(k,current,f,q)
    if (a<0 || b<0) return "n/a"
    return sprintf("%.1f → %.1f",a,b)
}
function mean(k,c,    frames) {
    frames=n[k,base,"input"]
    return sprintf("%.2f → %.2f",work[k,base,c]/frames,work[k,current,c]/frames)
}
function countSpikes(k,p,r,x) {
    if (x>1000) slow[k,p]++
    if (x>2000) { spikes[k,p]++; runSpikes[k,p,r]++ }
    if (x*60>1000000) overBudget[k,p]++
}
$1 == -1 { invalid=1; exit 1 }
{
    record($2,$3,$4,$1+0)
    if ($4=="input") {
        if ($5+0>runs) runs=$5+0
        for (i=6;i<=12;i++) work[$2,$3,i]+=$i
    }
    if ($4=="cpu") {
        record($2,$3,"cpu"$5,$1+0)
        record($2,$3,($6==0 ? "tap" : "tick"),$1+0)
        record("all",$3,"cpu"$5,$1+0)
        if ($6==0) {
            record($2,$3,"tap"$5,$1+0)
            record("all",$3,"tap"$5,$1+0)
        }
    }
    if ($4=="peak") peak[$2,$3,$5]=$1+0
    if ($4=="gpu") {
        record("all",$3,"gpu",$1+0)
        record($2,$3,"run"$5,$1+0)
        record("all",$3,"run"$5,$1+0)
        countSpikes($2,$3,$5,$1+0)
        countSpikes("all",$3,$5,$1+0)
        if ($1+0>1000) over[$3,$5]++
    }
}
END {
    if (invalid) exit 1
    split("fan dial sync all",cases," ")
    name["fan"]="Fan"; name["dial"]="Dial"; name["sync"]="Sync toggle"; name["all"]="All controls"
    for (j=1;j<=3;j++) {
        k=cases[j]
        if (!n[k,base,"input"] || n[k,base,"input"]!=n[k,current,"input"]) {
            print "Missing or unequal frame counts for " k > "/dev/stderr"
            exit 1
        }
    }
    print "# Cabin climate benchmark\n"
    print "[Method](../../bench/README.md) · [Hardware and versions](system.txt) · [Raw samples](raw.csv)\n"
    print "**Phase " base " → Phase " current "** on Metal with animations enabled. Times are in microseconds. Negative changes mean less time. Each pair matches the run, workload, gesture, tick and animation time.\n"
    print "## All animated frames\n"
    print "| GPU measure | Phase " base " → Phase " current " | Change |"
    print "| --- | ---: | ---: |"
    printf "| Median | %s | %s |\n",pair("all","gpu"),change("all","gpu")
    printf "| p95 | %s | %s |\n",pair("all","gpu",95),change("all","gpu",95)
    printf "| p99 | %s | %s |\n",pair("all","gpu",99),change("all","gpu",99)
    printf "| Maximum | %s | %s |\n",pair("all","gpu",100),change("all","gpu",100)
    printf "\nAcross %d timed pairs, %d Phase " base " frames and %d Phase " current " frames exceeded 1 ms of GPU time. This pools all three controls, weighted by their frame counts.\n\n",n["all",base,"gpu"],slow["all",base],slow["all",current]
    print "## CPU per frame\n"
    print "| Workload | Frames per phase | Input median | Input p95 | Qt sync median | Qt sync p95 | Combined median | Change | Combined p95 | Change |"
    print "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"
    for (j=1;j<=3;j++) {
        k=cases[j]
        printf "| %s | %d | %s | %s | %s | %s | %s | %s | %s | %s |\n",
               name[k],n[k,base,"input"],pair(k,"input"),pair(k,"input",95),
               pair(k,"sync"),pair(k,"sync",95),pair(k,"cpu"),change(k,"cpu"),
               pair(k,"cpu",95),change(k,"cpu",95)
    }
    print "\nCombined CPU adds input or animation handling and Qt scene synchronization **within each frame** before computing statistics. These elapsed intervals cover part of the CPU work. They cannot establish CPU utilization.\n"
    print "## GPU per frame\n"
    print "| Workload | Timed pairs | Median | Change | p95 | Change | p99 | Change | Maximum | Frames over 1 ms |"
    print "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"
    for (j=1;j<=3;j++) {
        k=cases[j]
        printf "| %s | %d | %s | %s | %s | %s | %s | %s | %s | %d → %d |\n",
               name[k],n[k,base,"gpu"],pair(k,"gpu"),change(k,"gpu"),pair(k,"gpu",95),
               change(k,"gpu",95),pair(k,"gpu",99),change(k,"gpu",99),pair(k,"gpu",100),
               slow[k,base],slow[k,current]
    }
    print "\nGPU times span the Metal command buffer, ending before the CPU reads the shared texture. Every frame pair requires two positive GPU times. The maximum is the slowest observed frame.\n"
    print "## GPU spikes\n"
    print "| Workload | Frames over 2 ms | Runs with fewer / equal / more frames over 2 ms | Frames over 1/60 s |"
    print "| --- | ---: | ---: | ---: |"
    for (j=1;j<=4;j++) {
        k=cases[j]
        fewer=more=0
        for (r=1;r<=runs;r++) {
            delta=runSpikes[k,current,r]-runSpikes[k,base,r]
            if (delta<0) fewer++
            if (delta>0) more++
        }
        printf "| %s | %d → %d | %d / %d / %d | %d → %d |\n",name[k],
               spikes[k,base],spikes[k,current],fewer,runs-fewer-more,more,
               overBudget[k,base],overBudget[k,current]
    }
    print "\nCounts compare Phase " current " with Phase " base " within each run. The 60 Hz budget is a reference for GPU time alone. This offscreen test does not measure dropped display frames.\n"
    print "## Complete gestures and frame capture\n"
    print "| Workload | Gesture pairs | GPU per gesture, median | Change | GPU per gesture, p95 | Wall per frame, median | Wall per frame, p95 |"
    print "| --- | ---: | ---: | ---: | ---: | ---: | ---: |"
    for (j=1;j<=3;j++) {
        k=cases[j]
        printf "| %s | %d | %s | %s | %s | %s | %s |\n",name[k],n[k,base,"gesture"],
               pair(k,"gesture"),change(k,"gesture"),pair(k,"gesture",95),
               pair(k,"wall"),pair(k,"wall",95)
    }
    print "\nGesture totals sum GPU time for all ticks with complete timing in both phases. Wall time includes synchronous GPU readback. It overlaps CPU and GPU time and cannot establish display frame rate.\n"
    print "## Consistency across paired runs\n"
    print "| Workload | Lower CPU median | Lower GPU maximum | Median of GPU maxima | Change |"
    print "| --- | ---: | ---: | ---: | ---: |"
    for (j=1;j<=4;j++) {
        k=cases[j]
        cpuLower=gpuLower=cpuPairs=0
        for (r=1;r<=runs;r++) {
            f="cpu" r
            if (n[k,base,f]) {
                cpuPairs++
                if (lowerMedian(k,f)) cpuLower++
            }
            if ((k,base,r) in peak && peak[k,current,r]<peak[k,base,r]) gpuLower++
        }
        printf "| %s | %d/%d | %d/%d | %s | %s |\n",name[k],cpuLower,cpuPairs,
               gpuLower,n[k,base,"peak"],pair(k,"peak"),change(k,"peak")
    }
    print "\nCounts show runs with a strictly lower combined CPU median or GPU maximum in Phase " current ". Each run contributes one maximum per phase if it has timed GPU pairs. The All controls row pools frames within each run before computing its median and maximum.\n"
    print "## Tap and animation CPU time\n"
    print "| Workload | Tap median | Change | Tap p95 | Change | Later ticks median | Change | Later ticks p95 |"
    print "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"
    for (j=1;j<=3;j++) {
        k=cases[j]
        printf "| %s | %s | %s | %s | %s | %s | %s | %s |\n",name[k],
               pair(k,"tap"),change(k,"tap"),pair(k,"tap",95),change(k,"tap",95),
               pair(k,"tick"),change(k,"tick"),pair(k,"tick",95)
    }
    print "\nThe tap includes press and release at tick zero. Later ticks advance the transition through settlement. Both include Qt synchronization.\n"
    print "## Tap CPU and GPU p99 by paired run\n"
    print "| Workload | Lower tap CPU median | Lower GPU p99 | Median of run GPU p99 values | Change |"
    print "| --- | ---: | ---: | ---: | ---: |"
    for (j=1;j<=4;j++) {
        k=cases[j]
        tapPairs=tapLower=p99Lower=0
        for (r=1;r<=runs;r++) {
            f="tap" r
            if (n[k,base,f]) {
                tapPairs++
                if (lowerMedian(k,f)) tapLower++
            }
            f="run" r
            if (!n[k,base,f]) continue
            a=stat(k,base,f,99)
            b=stat(k,current,f,99)
            if (b<a) p99Lower++
            insertP99(k,base,a)
            insertP99(k,current,b)
        }
        printf "| %s | %d/%d | %d/%d | %s | %s |\n",name[k],tapLower,tapPairs,
               p99Lower,n[k,base,"runP99"],pair(k,"runP99"),change(k,"runP99")
    }
    print "\nCounts show runs with a strictly lower value in Phase " current ". Each run contributes one tap median and, where timed GPU pairs exist, one GPU p99 per phase. GPU p99 includes every tick. With complete timing, nearest-rank p99 for each control selects its second-slowest frame at 16 gestures per run and its slowest at eight. The GPU per frame table pools frames across runs.\n"
    if (runs>1 && runs%2==0) {
        for (r=1;r<=runs;r++)
            for (p=base;p<=current;p++)
                countOver[(r<=runs/2 ? 1 : 2),p]+=over[p,r]
        print "## Distribution of GPU spikes\n"
        print "| Run numbers | Phase " base " over 1 ms | Phase " current " over 1 ms |"
        print "| --- | ---: | ---: |"
        printf "| 1–%d | %d | %d |\n",runs/2,countOver[1,base],countOver[1,current]
        printf "| %d–%d | %d | %d |\n\n",runs/2+1,runs,countOver[2,base],countOver[2,current]
        print "This split shows whether spikes clustered in one half of the session. All runs contribute to the pooled statistics.\n"
    }
    print "## GPU p95 by paired run\n"
    print "| Run | Fan | Dial | Sync toggle |"
    print "| --- | ---: | ---: | ---: |"
    for (r=1;r<=runs;r++) {
        printf "| %d |",r
        for (j=1;j<=3;j++) {
            k=cases[j]; f="run"r
            if (n[k,base,f]) {
                pairs[j]++
                if (stat(k,current,f,95)<stat(k,base,f,95)) lower[j]++
            }
            printf " %s |",pair(k,f,95)
        }
        print ""
    }
    printf "| **Lower in Phase " current "** | %d/%d | %d/%d | %d/%d |\n\n",lower[1],pairs[1],lower[2],pairs[2],lower[3],pairs[3]
    print "Per-frame and gesture tables pool samples across runs. Percentiles use nearest rank. Changes use unrounded statistics.\n"
    print "## Mean work per frame\n"
    print "| Workload | Tile bytes | Mesh bytes | Changed text nodes | Changed nodes | Layout visits | Regions reused | Regions rebuilt |"
    print "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"
    for (j=1;j<=3;j++) {
        k=cases[j]
        printf "| %s | %s | %s | %s | %s | %s | %s | %s |\n",name[k],
               mean(k,6),mean(k,7),mean(k,8),mean(k,9),mean(k,10),mean(k,11),mean(k,12)
    }
    print "\nByte counters measure emitted tiles, vertices and indices. Qt internal uploads and driver traffic are excluded."
}
'
