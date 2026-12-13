# The skirmish smoke test keeps the same starting force on screen through
# the first few seconds. Look for entire groups vanishing for a single frame.
/^\[draws\]/ {
    if (!n) start=$2
    if ($2-start<=4500) {
        if (n>=2 && a>2 && !b && $5>2) drops++
        if (n>=2 && c>2 && !d && $6>2) drops++
        a=b; b=$5
        c=d; d=$6
        n++
    }
}
END {
    printf("Tracked %d frames, %d single-frame group losses\n",n,drops)
    if(n<3 || drops)exit 1
}
