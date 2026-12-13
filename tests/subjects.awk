# Count objects that vanish for exactly one displayed frame in a fixed
# camera shot. Unlike the batch check this observes the final mesh list.
# Camera changes, classic mode and long gaps break the comparison.
$1=="[presented]" {
    split("",current)
    for(i=5;i<=NF;i++)current[$i]=1
    if(n>1 && $2-previous<=100 && previous-older<=100 &&
            $3==x && $4==y && x==x0 && y==y0){
        for(id in current)if((id in before)&&!(id in last)){
            missing++
            if(missing<6)printf("One-frame gap at %s ms in %s\n",previous,id)
        }
        checked++
    }
    split("",before)
    for(id in last)before[id]=1
    split("",last)
    for(id in current)last[id]=1
    older=previous;previous=$2;x0=x;y0=y;x=$3;y=$4;n++
}
END{
    printf("Compared %d displayed frames, %d isolated object gaps\n",checked,missing)
    if(checked<2||missing)exit 1
}
