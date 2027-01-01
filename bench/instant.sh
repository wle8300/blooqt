#!/bin/bash
# Recheck the original one-frame regression on the same machine and inputs.
set -euo pipefail
export LC_ALL=C
awk -F, '
    NR==1 { if ($15!="gpu_us") exit 2; next }
    NF!=18 || $1!~/^[234]$/ || $3!="sync" || $5!=0 || $15<=0 {exit 2}
    {
        id=$2 "/" $4
        if(seen[id,$1]++) exit 2
        ids[id]=1
        print $15,$1
    }
    END {for(id in ids) for(p=2;p<=4;p++) if(!seen[id,p])exit 2}
' "$1" | sort -n | awk '
    {t[$2,++n[$2]]=$1}
    END{
        if(!n[2] || n[2]!=n[3] || n[3]!=n[4])exit 2
        print "# Sync regression check\n"
        print "This control run repeats the original single-frame workload with motion off. The [main comparison](../results.md) has motion enabled. Both use whole Metal command buffers including capture.\n"
        print "| Version | Frames | Median GPU (µs) | GPU p95 (µs) | Change from Phase 2 |"
        print "|---|---:|---:|---:|---:|"
        for(p=2;p<=4;p++){
            m[p]=(t[p,int((n[p]+1)/2)]+t[p,int((n[p]+2)/2)])/2
            printf "| Phase %d | %d | %.1f | %.1f | %+.1f%% |\n",p,n[p],m[p],t[p,int((n[p]*95+99)/100)],100*(m[p]/m[2]-1)
        }
        printf "\nPhase 4 versus Phase 3 changed by %+.1f%% in median GPU time.\n\n",100*(m[4]/m[3]-1)
        print "[Raw samples](raw.csv) · [Hardware and versions](system.txt) · [Method](../../../bench/README.md)"
    }
'
