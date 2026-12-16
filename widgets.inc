// Compiled with a private copy of the host controls. Owner-drawn combos and
// lists can override the usual text messages. Copy their underlying strings
// on the window thread while the item array is owned by the control.
void auroraItemText(unsigned h,int index,char *out){
    win_t *c=W(h);out[0]=0;
    if(!c)return;
    const char *s=index<0?c->text:(index<c->nitems&&c->items?c->items[index].text:NULL);
    if(s&&strncmp(s,"GUI:",4))snprintf(out,96,"%.95s",s);
}

// The control's own text, including untranslated "GUI:" keys.
void auroraRawText(unsigned h,char *out){
    win_t *c=W(h);out[0]=0;
    if(c)snprintf(out,96,"%.95s",c->text);
}

// Custom game controls can intercept the standard dropdown
// messages. Read the same extents the host uses for its mouse hit tests.
int auroraDropdownHeight(unsigned h){
    win_t *c=W(h);
    return c&&c->dropped?c->drop_h:0;
}
