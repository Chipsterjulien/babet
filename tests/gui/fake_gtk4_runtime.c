#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stddef.h>
#include "fake_cairo.inc"

#define MAX_WIDGETS 128

typedef void (*FakeCallback)(void);
typedef void (*FakeClosureNotify)(void *, void *);
typedef int (*FakeSourceCallback)(void *);
typedef void (*WidgetSignal)(void *, void *);
typedef void (*DrawCallback)(void *, void *, int, int, void *);
typedef void (*DrawNotify)(void *);
typedef void (*PressedSignal)(void *, int, double, double, void *);
typedef void (*DragSignal)(void *, double, double, void *);
typedef unsigned int (*DropMotionSignal)(void *, double, double, void *);
typedef void (*DropLeaveSignal)(void *, void *);
typedef int (*DropSignal)(void *, const void *, double, double, void *);
typedef void (*MotionSignal)(void *, double, double, void *);
typedef void (*LeaveSignal)(void *, void *);
typedef int (*KeyPressedSignal)(void *, unsigned int, unsigned int, unsigned int, void *);
typedef void (*KeyReleasedSignal)(void *, unsigned int, unsigned int, unsigned int, void *);
typedef void (*NotifySignal)(void *, void *, void *);
typedef int (*CloseRequestSignal)(void *, void *);
typedef void (*DragSourceBeginSignal)(void *, void *, void *);
typedef void (*DragSourceEndSignal)(void *, void *, int, void *);
typedef int (*DragSourceCancelSignal)(void *, void *, int, void *);

typedef struct FakeDateTime {
    int year, month, day;
} FakeDateTime;

typedef struct FakeValue {
    const char *text;
    void *files;
} FakeValue;

typedef struct FakeWidget {
    unsigned int rich_drop_types;
    struct FakeWidget *rich_tags[32];
    unsigned char *rich_marks[32];
    size_t rich_tag_count;
    int kind; /* widgets/controllers use small stable fixture-only kind IDs */
    int refs;
    struct FakeWidget *file_owned[3];
    struct FakeWidget *file_items[64];
    unsigned int file_count;
    int floating;
    int alive;
    int clicked;
    struct FakeWidget *parent;
    struct FakeWidget *box_children[MAX_WIDGETS];
    size_t box_child_count;
    FakeCallback destroy_cb;
    void *destroy_data;
    FakeCallback clicked_cb;
    void *clicked_data;
    FakeClosureNotify clicked_destroy_notify;
    FakeCallback changed_cb;
    void *changed_data;
    FakeClosureNotify changed_destroy_notify;
    FakeCallback activate_cb;
    void *activate_data;
    FakeClosureNotify activate_destroy_notify;
    FakeCallback calendar_view_cb[4];
    void *calendar_view_data[4];
    FakeClosureNotify calendar_view_destroy[4];
    int activated;
    int editable;
    char *text;
    DrawCallback draw_cb;
    void *draw_data;
    DrawNotify draw_notify;
    int width, height, dirty;
    double minimum, maximum, step, value;
    unsigned int digits;
    int numeric;
    int expanded;
    struct FakeWidget *expander_child; /* owned; parented only while expanded */
    FakeCallback drag_cb[3];
    void *drag_data[3];
    FakeClosureNotify drag_destroy[3];
    int year, month, day;
    unsigned char calendar_marks[32];
    unsigned int calendar_event_index;
    int margin_top, margin_bottom, margin_start, margin_end;
    int hexpand, vexpand, visible, sensitive, presented;
    unsigned int gesture_button, current_button;
    FakeCallback pressed_cb;
    void *pressed_data;
    FakeClosureNotify pressed_destroy_notify;
    int pressed;
    double drag_event_x, drag_event_y; /* surface coords of most recent drag event */
    unsigned int dnd_actions;
    unsigned int selected_action;
    unsigned int event_state;
    struct FakeWidget *dnd_source; /* weak synthetic GdkDrop -> GdkDrag */
    int dnd_preload;
    int dnd_active;
    int dnd_in_drop;
    int dnd_external; /* transfer from another process: shared GdkDrop, no GdkDrag */
    struct FakeWidget *dnd_content;
    struct FakeWidget *dnd_icon; /* owned by source */
    struct FakeWidget *paintable_widget; /* weak; kind 25 */
    FakeValue dnd_value;
    FakeCallback dnd_cb[4]; /* enter, motion, leave, drop */
    void *dnd_data[4];
    FakeClosureNotify dnd_destroy[4];
    FakeCallback released_cb;
    void *released_data;
    FakeClosureNotify released_destroy_notify;
    FakeCallback motion_cb[3]; /* enter, motion, leave */
    void *motion_data[3];
    FakeClosureNotify motion_destroy[3];
    FakeCallback key_cb[2]; /* pressed, released */
    void *key_data[2];
    FakeClosureNotify key_destroy[2];
    FakeCallback position_cb;
    void *position_data;
    FakeClosureNotify position_destroy;
    FakeCallback close_request_cb;
    void *close_request_data;
    FakeClosureNotify close_request_destroy;
    int in_close_request; /* GtkWindowPrivate.in_emit_close_request */
    FakeCallback drag_source_cb[3]; /* begin, end, cancel */
    void *drag_source_data[3];
    FakeClosureNotify drag_source_destroy[3];
    int position;
    int wrap_mode;
    int label_wrap;
    int label_wrap_mode;
    float label_xalign;
    int propagation_phase;
    int halign, valign;
    int has_focus;
    int pointer_full;
    int desktop_emitted;
    double pos_x, pos_y;
    struct FakeWidget *paned_child[2];
    struct FakeWidget *attached_popover;
} FakeWidget;

static FakeWidget *widgets[MAX_WIDGETS];
static size_t widget_count;
/* GdkDrop shared by every target of an external transfer, as in GTK. */
static FakeWidget fake_external_drop;
static unsigned int next_source_id = 1;
static int in_draw;

#ifdef BABET_FAKE_GTK_OOM_PROBE
static size_t owned_text_copies;
size_t babet_fake_gtk_text_copies(void) { return owned_text_copies; }
size_t babet_fake_gtk_live_widgets(void)
{
    size_t alive = 0;
    for (size_t i = 0; i < widget_count; ++i)
        if (widgets[i] && widgets[i]->alive) ++alive;
    return alive;
}
#endif

static void log_line(const char *prefix, const char *value)
{
    const char *path = getenv("BABET_FAKE_GTK_LOG");
    if (!path || !*path) return;
    FILE *stream = fopen(path, "a");
    if (!stream) return;
    fputs(prefix, stream);
    if (value) fputs(value, stream);
    fputc('\n', stream);
    fclose(stream);
}

static FakeWidget *make_widget(int kind, const char *text)
{
    size_t slot = 0;
    while (slot < widget_count && widgets[slot]) ++slot;
    if (slot == MAX_WIDGETS) return NULL;
    FakeWidget *w = (FakeWidget *)calloc(1, sizeof(*w));
    if (!w) return NULL;
    w->kind = kind;
    w->refs = 1;
    w->floating = kind != 1;
    w->alive = 1;
    w->editable = 1;
    w->visible = 1;
    w->sensitive = 1;
    w->label_xalign = 0.5f;
    if (kind == 9) { w->year = 2026; w->month = 10; w->day = 7; }
    if (!text) text = "";
    w->text = (char *)malloc(strlen(text) + 1);
    if (!w->text) { free(w); return NULL; }
    strcpy(w->text, text);
    widgets[slot] = w;
    if (slot == widget_count) ++widget_count;
    return w;
}

static WidgetSignal as_widget_signal(FakeCallback cb)
{
    WidgetSignal typed = NULL;
    memcpy(&typed, &cb, sizeof(typed));
    return typed;
}

static PressedSignal as_pressed_signal(FakeCallback cb)
{
    PressedSignal typed = NULL;
    memcpy(&typed, &cb, sizeof(typed));
    return typed;
}

static DragSignal as_drag_signal(FakeCallback cb)
{
    DragSignal typed = NULL;
    memcpy(&typed, &cb, sizeof(typed));
    return typed;
}

static DropMotionSignal as_drop_motion_signal(FakeCallback cb)
{
    DropMotionSignal typed = NULL;
    memcpy(&typed, &cb, sizeof(typed));
    return typed;
}

static DropLeaveSignal as_drop_leave_signal(FakeCallback cb)
{
    DropLeaveSignal typed = NULL;
    memcpy(&typed, &cb, sizeof(typed));
    return typed;
}

static DropSignal as_drop_signal(FakeCallback cb)
{
    DropSignal typed = NULL;
    memcpy(&typed, &cb, sizeof(typed));
    return typed;
}

static MotionSignal as_motion_signal(FakeCallback cb)
{ MotionSignal typed = NULL; memcpy(&typed, &cb, sizeof(typed)); return typed; }
static LeaveSignal as_leave_signal(FakeCallback cb)
{ LeaveSignal typed = NULL; memcpy(&typed, &cb, sizeof(typed)); return typed; }
static KeyPressedSignal as_key_pressed_signal(FakeCallback cb)
{ KeyPressedSignal typed = NULL; memcpy(&typed, &cb, sizeof(typed)); return typed; }
static KeyReleasedSignal as_key_released_signal(FakeCallback cb)
{ KeyReleasedSignal typed = NULL; memcpy(&typed, &cb, sizeof(typed)); return typed; }
static NotifySignal as_notify_signal(FakeCallback cb)
{ NotifySignal typed = NULL; memcpy(&typed, &cb, sizeof(typed)); return typed; }
static CloseRequestSignal as_close_request_signal(FakeCallback cb)
{ CloseRequestSignal typed = NULL; memcpy(&typed, &cb, sizeof(typed)); return typed; }
static DragSourceBeginSignal as_drag_source_begin_signal(FakeCallback cb)
{ DragSourceBeginSignal typed = NULL; memcpy(&typed, &cb, sizeof(typed)); return typed; }
static DragSourceEndSignal as_drag_source_end_signal(FakeCallback cb)
{ DragSourceEndSignal typed = NULL; memcpy(&typed, &cb, sizeof(typed)); return typed; }
static DragSourceCancelSignal as_drag_source_cancel_signal(FakeCallback cb)
{ DragSourceCancelSignal typed = NULL; memcpy(&typed, &cb, sizeof(typed)); return typed; }

static void free_widget_storage(FakeWidget *w) {
    for(size_t i=0;i<widget_count;++i)if(widgets[i]==w){widgets[i]=NULL;break;}
    free(w->text);free(w);
}
static void destroy_widget(FakeWidget *w)
{
    if (in_draw) { fputs("native destruction during drawing\n", stderr); abort(); }
    if (!w || !w->alive) return;
    for (size_t i = 0; i < widget_count; ++i)
        if (widgets[i] && widgets[i]->paintable_widget == w)
            widgets[i]->paintable_widget = NULL;
    for (int j = 0; j < 3; ++j) if (w->file_owned[j]) {
        FakeWidget *held = w->file_owned[j]; w->file_owned[j] = NULL;
        if (--held->refs == 0) destroy_widget(held);
    }
    for (unsigned int j = 0; j < w->file_count; ++j)
        if (--w->file_items[j]->refs == 0) destroy_widget(w->file_items[j]);
    for (size_t j=0;j<w->rich_tag_count;++j) {
        free(w->rich_marks[j]);
        if (--w->rich_tags[j]->refs == 0) destroy_widget(w->rich_tags[j]);
    }
    if (w->expander_child) {
        FakeWidget *held = w->expander_child;
        w->expander_child = NULL;
        if (held->alive) {
            if (held->parent == w) held->parent = NULL;
            if (--held->refs == 0) destroy_widget(held);
        }
    }
    for (size_t i = 0; i < widget_count; ++i) {
        FakeWidget *child = widgets[i];
        if (child && child->alive && child->parent == w) {
            // GtkLabel/GtkButton do not dispose arbitrary context-popover
            // children. The binding must unparent them from destroy itself.
            if (child->kind == 29 && (w->kind == 3 || w->kind == 4)) continue;
            child->parent = NULL;
            if (--child->refs == 0) destroy_widget(child);
        }
    }
    w->alive = 0;
    if (w->destroy_cb) {
        WidgetSignal cb = as_widget_signal(w->destroy_cb);
        cb(w, w->destroy_data);
    }
    for (size_t i = 0; i < widget_count; ++i) {
        if (widgets[i] && widgets[i]->alive && widgets[i]->parent == w) {
            fputs("destroyed GTK widget still has a context popover child\n", stderr);
            abort();
        }
    }
    if (w->clicked_destroy_notify) {
        FakeClosureNotify notify = w->clicked_destroy_notify;
        w->clicked_destroy_notify = NULL;
        log_line("closure-notify:clicked", NULL);
        notify(w->clicked_data, NULL);
    }
    if (w->changed_destroy_notify) {
        log_line("closure-notify:changed", NULL);
        w->changed_destroy_notify(w->changed_data, NULL);
    }
    if (w->activate_destroy_notify) {
        log_line("closure-notify:activate", NULL);
        w->activate_destroy_notify(w->activate_data, NULL);
    }
    for (int i = 0; i < 4; ++i) if (w->calendar_view_destroy[i]) {
        log_line("closure-notify:calendar-view", NULL);
        w->calendar_view_destroy[i](w->calendar_view_data[i], NULL);
    }
    if (w->pressed_destroy_notify) {
        log_line("closure-notify:pressed", NULL);
        w->pressed_destroy_notify(w->pressed_data, NULL);
    }
    for (int i = 0; i < 3; ++i) if (w->drag_destroy[i])
        w->drag_destroy[i](w->drag_data[i], NULL);
    for (int i = 0; i < 4; ++i) if (w->dnd_destroy[i])
        w->dnd_destroy[i](w->dnd_data[i], NULL);
    if (w->released_destroy_notify) w->released_destroy_notify(w->released_data, NULL);
    for (int i = 0; i < 3; ++i) if (w->motion_destroy[i])
        w->motion_destroy[i](w->motion_data[i], NULL);
    for (int i = 0; i < 2; ++i) if (w->key_destroy[i])
        w->key_destroy[i](w->key_data[i], NULL);
    if (w->position_destroy) w->position_destroy(w->position_data, NULL);
    if (w->close_request_destroy) w->close_request_destroy(w->close_request_data, NULL);
    for (int i = 0; i < 3; ++i) if (w->drag_source_destroy[i])
        w->drag_source_destroy[i](w->drag_source_data[i], NULL);
    if (w->dnd_content) {
        FakeWidget *content = w->dnd_content;
        w->dnd_content = NULL;
        if (content->alive && --content->refs == 0) destroy_widget(content);
    }
    if (w->dnd_icon) {
        FakeWidget *icon = w->dnd_icon;
        w->dnd_icon = NULL;
        if (--icon->refs == 0) destroy_widget(icon);
    }
    /* Destruction markers are part of the fake-runtime lifetime contract.
     * Keep desktop targets/controllers observable so failure-injection tests
     * can distinguish a real leak from a missing test probe. */
    if (w->kind == 1) log_line("destroy:window", NULL);
    if (w->kind == 3) log_line("destroy:label", NULL);
    if (w->kind == 10) log_line("destroy:gestureClick", NULL);
    if (w->kind == 26) log_line("destroy:paned", NULL);
    if (w->kind == 30) log_line("destroy:pointerMotion", NULL);
    if (w->kind == 31) log_line("destroy:keyController", NULL);
    if (w->kind == 22) log_line("destroy:dragSource", NULL);
    if (w->kind == 25) log_line("destroy:widgetPaintable", NULL);
    if (w->kind == 5) log_line("destroy:entry", NULL);
    if (w->kind == 7) log_line("destroy:scrolledWindow", NULL);
    if (w->kind == 8) log_line("destroy:spinButton", NULL);
    if (w->kind == 9) log_line("destroy:calendar", NULL);
    if (w->draw_notify) w->draw_notify(w->draw_data);
    if (w->kind == 6) log_line("destroy:drawingArea", NULL);
    if (w->kind == 15) log_line("destroy:progressBar", NULL);
    if (w->kind == 23) log_line("destroy:dropTarget", NULL);
    /* GTK drops its toplevel reference, but signal/binding pins keep storage alive. */
    if(w->kind==1 && w->refs>0 && --w->refs>0)return;
    free_widget_storage(w);
}

static void set_text(FakeWidget *w, const char *text)
{
    char *copy = (char *)malloc(strlen(text) + 1);
    if (!copy) abort();
    strcpy(copy, text);
    free(w->text);
    w->text = copy;
}

void gtk_disable_setlocale(void) { log_line("disable_setlocale", NULL); }
int gtk_init_check(void) { log_line("init_check", NULL); return 1; }
void g_set_prgname(const char *name) { log_line("prgname:", name); }
void gtk_window_set_default_icon_name(const char *name) { log_line("default-icon:", name); }

void *gtk_window_new(void) { return make_widget(1, NULL); }
void gtk_window_set_title(void *p, const char *t) { (void)p; log_line("title:", t); }
void gtk_window_set_default_size(void *p,int x,int y) { FakeWidget *w=p;w->width=x;w->height=y; }
void gtk_window_set_child(void *parent_p, void *child_p)
{
    FakeWidget *parent = (FakeWidget *)parent_p;
    FakeWidget *child = (FakeWidget *)child_p;
    if (!parent || !child) return;
    child->parent = parent;
    ++child->refs;
}
void gtk_window_present(void *p) { ((FakeWidget *)p)->presented = 1; log_line("present", NULL); }
int gtk_widget_get_mapped(void *p)
{
    for (FakeWidget *w = (FakeWidget *)p; w; w = w->parent) {
        if (!w->alive || !w->visible) return 0;
        if (w->kind == 1) return w->presented;
    }
    return 0;
}
void gtk_window_destroy(void *p) { destroy_widget((FakeWidget *)p); }
void g_object_unref(void *p);
/* Mirrors gtk_window_emit_close_request(): GTK guards the emission against
 * re-entrancy and reports a nested request as handled. The caller holds a
 * reference, so the storage outlives a handler that destroys the window. */
static int emit_close_request(FakeWidget *w)
{
    if (w->in_close_request) return 1;
    if (!w->close_request_cb) return 0;
    w->in_close_request = 1;
    const int handled = as_close_request_signal(w->close_request_cb)(w, w->close_request_data);
    w->in_close_request = 0;
    return handled;
}
/* Mirrors gtk_window_close(): a no-op on a window that was never realized
 * (never presented here) and while a close-request is already being emitted. */
void gtk_window_close(void *p) {
    FakeWidget *w=p;
    if(!w->presented||w->in_close_request)return;
    ++w->refs;
    const int veto=emit_close_request(w);
    if(w->alive&&!veto)destroy_widget(w);
    g_object_unref(w);
}

void gtk_window_set_transient_for(void *p, void *parent) { (void)p; (void)parent; log_line("window-transient:", parent ? "set" : "clear"); }
void gtk_window_set_modal(void *p, int modal) { ((FakeWidget *)p)->expanded = !!modal; log_line("window-modal:", modal ? "1" : "0"); }
void gtk_window_set_icon_name(void *p, const char *name) { (void)p; log_line("window-icon:", name ? name : ""); }

void *gtk_box_new(int orientation, int spacing)
{ (void)orientation; (void)spacing; return make_widget(2, NULL); }
static void log_box_order(FakeWidget *parent)
{
    const char *path = getenv("BABET_FAKE_GTK_LOG");
    if (!path || !*path || !parent || parent->kind != 2) return;
    FILE *stream = fopen(path, "a");
    if (!stream) return;
    fputs("box-order:", stream);
    for (size_t i = 0; i < parent->box_child_count; ++i) {
        if (i) fputc(',', stream);
        FakeWidget *child = parent->box_children[i];
        if (child && child->text) fputs(child->text, stream);
    }
    fputc('\n', stream);
    fclose(stream);
}

void *gtk_separator_new(int orientation) { (void)orientation; return make_widget(32, NULL); }
void gtk_box_append(void *parent_p, void *child_p)
{
    FakeWidget *parent = (FakeWidget *)parent_p;
    FakeWidget *child = (FakeWidget *)child_p;
    if (!parent || !child) return;
    child->parent = parent;
    ++child->refs;
    if (parent->kind == 2) {
        if (parent->box_child_count >= MAX_WIDGETS) abort();
        parent->box_children[parent->box_child_count++] = child;
    }
}
void gtk_box_remove(void *parent_p, void *child_p)
{
    FakeWidget *parent = (FakeWidget *)parent_p;
    FakeWidget *child = (FakeWidget *)child_p;
    if (!parent || !child || child->parent != parent) return;
    if (parent->kind == 2) {
        size_t index = parent->box_child_count;
        for (size_t i = 0; i < parent->box_child_count; ++i)
            if (parent->box_children[i] == child) { index = i; break; }
        if (index == parent->box_child_count) abort();
        for (size_t i = index + 1; i < parent->box_child_count; ++i)
            parent->box_children[i - 1] = parent->box_children[i];
        parent->box_children[--parent->box_child_count] = NULL;
    }
    child->parent = NULL;
    log_line("box-remove:", child->text);
    if (--child->refs == 0) destroy_widget(child);
}
void gtk_box_reorder_child_after(void *parent_p, void *child_p, void *sibling_p)
{
    FakeWidget *parent = (FakeWidget *)parent_p;
    FakeWidget *child = (FakeWidget *)child_p;
    FakeWidget *sibling = (FakeWidget *)sibling_p;
    if (!parent || parent->kind != 2 || !child || child->parent != parent ||
        (sibling && sibling->parent != parent) || child == sibling) abort();

    size_t from = parent->box_child_count;
    size_t sibling_index = parent->box_child_count;
    for (size_t i = 0; i < parent->box_child_count; ++i) {
        if (parent->box_children[i] == child) from = i;
        if (sibling && parent->box_children[i] == sibling) sibling_index = i;
    }
    if (from == parent->box_child_count || (sibling && sibling_index == parent->box_child_count))
        abort();

    FakeWidget *moving = parent->box_children[from];
    for (size_t i = from + 1; i < parent->box_child_count; ++i)
        parent->box_children[i - 1] = parent->box_children[i];
    --parent->box_child_count;

    size_t insert = 0;
    if (sibling) {
        /* sibling_index was measured before removing child. Adjust it if the
           removed child was before the sibling, then insert immediately after. */
        if (from < sibling_index) --sibling_index;
        insert = sibling_index + 1;
    }
    for (size_t i = parent->box_child_count; i > insert; --i)
        parent->box_children[i] = parent->box_children[i - 1];
    parent->box_children[insert] = moving;
    ++parent->box_child_count;

    log_line("box-reorder:", child->text);
    log_box_order(parent);
}

static void fake_replace_parented_child(FakeWidget *parent, FakeWidget **slot, FakeWidget *child)
{
    FakeWidget *old = *slot;
    if (old == child) return;
    if (old) {
        *slot = NULL;
        if (old->parent == parent) old->parent = NULL;
        if (--old->refs == 0) destroy_widget(old);
    }
    if (child) {
        if (child->parent) abort();
        child->parent = parent;
        ++child->refs;
        *slot = child;
    }
}
void *gtk_paned_new(int orientation) { (void)orientation; return make_widget(26, NULL); }
void gtk_paned_set_start_child(void *p, void *c)
{
    FakeWidget *w=(FakeWidget*)p, *child=(FakeWidget*)c;
    fake_replace_parented_child(w,&w->paned_child[0],child);
    log_line(child ? "paned-start:set:" : "paned-start:clear", child ? child->text : NULL);
}
void gtk_paned_set_end_child(void *p, void *c)
{
    FakeWidget *w=(FakeWidget*)p, *child=(FakeWidget*)c;
    fake_replace_parented_child(w,&w->paned_child[1],child);
    log_line(child ? "paned-end:set:" : "paned-end:clear", child ? child->text : NULL);
}
void gtk_paned_set_position(void *p, int position)
{
    FakeWidget *w=(FakeWidget*)p; w->position=position;
    if (w->position_cb) as_notify_signal(w->position_cb)(w, NULL, w->position_data);
}
int gtk_paned_get_position(void *p) { return ((FakeWidget*)p)->position; }
void gtk_paned_set_resize_start_child(void *p, int v) { (void)p; (void)v; }
void gtk_paned_set_resize_end_child(void *p, int v) { (void)p; (void)v; }
void gtk_paned_set_shrink_start_child(void *p, int v) { (void)p; (void)v; }
void gtk_paned_set_shrink_end_child(void *p, int v) { (void)p; (void)v; }
void gtk_paned_set_wide_handle(void *p, int v) { (void)p; (void)v; }
void *gtk_scrolled_window_new(void) { return make_widget(7, NULL); }
void gtk_scrolled_window_set_child(void *parent_p, void *child_p)
{
    FakeWidget *parent = (FakeWidget *)parent_p;
    FakeWidget *child = (FakeWidget *)child_p;
    if (!parent) return;
    for (size_t i = 0; i < widget_count; ++i) {
        FakeWidget *old = widgets[i];
        if (old && old->alive && old->parent == parent) {
            old->parent = NULL;
            if (--old->refs == 0) destroy_widget(old);
        }
    }
    if (child) {
        child->parent = parent;
        ++child->refs;
        log_line("scrolled-child:set", NULL);
    } else {
        log_line("scrolled-child:clear", NULL);
    }
}

void *gtk_fixed_new(void) { return make_widget(11, NULL); }
void gtk_fixed_put(void *p, void *c, double x, double y)
{ FakeWidget *child=(FakeWidget*)c; child->pos_x=x; child->pos_y=y; gtk_box_append(p, c); }
void gtk_fixed_move(void *p, void *c, double x, double y)
{ (void)p; FakeWidget *child=(FakeWidget*)c; child->pos_x=x; child->pos_y=y; log_line("fixed-move", NULL); }
void gtk_fixed_remove(void *p, void *c) { gtk_box_remove(p, c); }
void *gtk_text_view_new(void) { return make_widget(12, NULL); }
void *gtk_text_view_get_buffer(void *p)
{
    FakeWidget *view = (FakeWidget *)p;
    for (size_t i = 0; i < widget_count; ++i)
        if (widgets[i] && widgets[i]->kind == 13 && widgets[i]->parent == view)
            return widgets[i];
    FakeWidget *buffer = make_widget(13, "");
    if (!buffer) return NULL;
    buffer->parent = view;
    buffer->floating = 0;
    return buffer;
}
void gtk_text_buffer_set_text(void *p, const char *t, int n)
{
    (void)n;
    FakeWidget *w = (FakeWidget *)p;
    set_text(w, t);
    for (size_t i=0;i<w->rich_tag_count;++i) { free(w->rich_marks[i]); w->rich_marks[i]=NULL; }
    if (w->changed_cb) {
        WidgetSignal cb = as_widget_signal(w->changed_cb);
        cb(w, w->changed_data);
    }
}
void g_object_get(void *p, const char *property, ...)
{
    FakeWidget *w = (FakeWidget *)p;
    if (strcmp(property, "text") != 0) abort();
    va_list args;
    va_start(args, property);
    char **result = va_arg(args, char **);
    *result = (char *)malloc(strlen(w->text) + 1);
    if (!*result) abort();
    strcpy(*result, w->text);
#ifdef BABET_FAKE_GTK_OOM_PROBE
    ++owned_text_copies;
#endif
    va_end(args);
}
void g_free(void *p)
{
#ifdef BABET_FAKE_GTK_OOM_PROBE
    if (p) {
        if (!owned_text_copies) abort();
        --owned_text_copies;
    }
#endif
    free(p);
}
#ifdef BABET_FAKE_GTK_OOM_PROBE
/* Simulate an asynchronous edit after a coroutine's setter has returned. */
void babet_fake_gtk_emit_text_changed(void)
{
    for (size_t i = 0; i < widget_count; ++i) {
        FakeWidget *w = widgets[i];
        if (w && w->kind == 13 && w->changed_cb) {
            as_widget_signal(w->changed_cb)(w, w->changed_data);
            return;
        }
    }
    abort();
}
#endif
void gtk_text_view_set_editable(void *p, int e) { ((FakeWidget *)p)->editable = e; }
void gtk_text_view_set_wrap_mode(void *p, int mode) { ((FakeWidget *)p)->wrap_mode = mode; log_line("text-wrap", NULL); }
void *gtk_check_button_new_with_label(const char *label) { return make_widget(14, label); }
void gtk_check_button_set_label(void *p, const char *s) { set_text((FakeWidget *)p, s); }
void gtk_check_button_set_active(void *p, int active)
{
    FakeWidget *w = (FakeWidget *)p;
    if (w->expanded == !!active) return;
    w->expanded = !!active;
    if (w->changed_cb) {
        WidgetSignal cb = as_widget_signal(w->changed_cb);
        cb(w, w->changed_data);
    }
}
int gtk_check_button_get_active(void *p) { return ((FakeWidget *)p)->expanded; }
void *gtk_progress_bar_new(void) { return make_widget(15, NULL); }
void gtk_progress_bar_set_fraction(void *p, double fraction) { ((FakeWidget *)p)->value = fraction; }
double gtk_progress_bar_get_fraction(void *p) { return ((FakeWidget *)p)->value; }
void gtk_progress_bar_set_text(void *p, const char *s) { set_text((FakeWidget *)p, s); }
void gtk_progress_bar_set_show_text(void *p, int show) { (void)p; (void)show; }
void *gtk_expander_new(const char *s) { return make_widget(16, s); }
void gtk_expander_set_label(void *p, const char *s) { set_text((FakeWidget *)p, s); }
/* Real GTK4: a collapsed expander only owns a reference to its child, which
   stays unparented (gtk_widget_get_parent() == NULL) until the expander is
   expanded. Expanding while that child got another parent is a Gtk-CRITICAL
   (gtk_box_append assertion), modelled here as an abort. */
void gtk_expander_set_child(void *p, void *c)
{
    FakeWidget *e = (FakeWidget *)p;
    FakeWidget *child = (FakeWidget *)c;
    if (!e || e->expander_child == child) return;
    FakeWidget *old = e->expander_child;
    if (old) {
        e->expander_child = NULL;
        if (old->parent == e) old->parent = NULL;
        if (--old->refs == 0) destroy_widget(old);
    }
    if (child) {
        if (child->parent) {
            fputs("gtk_expander_set_child: child already has a parent\n", stderr);
            abort();
        }
        e->expander_child = child;
        ++child->refs;
        if (e->expanded) child->parent = e;
    }
}
void gtk_expander_set_expanded(void *p, int v)
{
    FakeWidget *e = (FakeWidget *)p;
    v = !!v;
    if (e->expanded == v) return;
    e->expanded = v;
    FakeWidget *child = e->expander_child;
    if (!child || !child->alive) return;
    if (v) {
        if (child->parent) {
            fputs("gtk_expander_set_expanded: child already has a parent\n", stderr);
            abort();
        }
        child->parent = e;
    } else if (child->parent == e) {
        child->parent = NULL;
    }
}
int gtk_expander_get_expanded(void *p) { return ((FakeWidget *)p)->expanded; }
void *gtk_gesture_drag_new(void) { return make_widget(21, NULL); }

size_t g_type_from_name(const char *name)
{
    if(!name) return 0;
    const char *names[]={"gchararray","gint","gboolean","gdouble","PangoUnderline","PangoStyle"};
    const size_t types[]={64,24,20,60,300,301};
    for(size_t i=0;i<6;++i) if(!strcmp(name,names[i])) return types[i];
    return 0;
}
int g_utf8_validate(const char *text, long length, const char **end)
{
    if (!text || length < 0) return 0;
    const unsigned char *p = (const unsigned char *)text;
    size_t n = (size_t)length;
    size_t i = 0;
    while (i < n) {
        unsigned char c = p[i];
        size_t extra = 0;
        if (c < 0x80) { ++i; continue; }
        if (c >= 0xC2 && c <= 0xDF) extra = 1;
        else if (c >= 0xE0 && c <= 0xEF) extra = 2;
        else if (c >= 0xF0 && c <= 0xF4) extra = 3;
        else { if (end) *end = text + i; return 0; }
        if (i + extra >= n) { if (end) *end = text + i; return 0; }
        for (size_t j = 1; j <= extra; ++j)
            if ((p[i + j] & 0xC0) != 0x80) { if (end) *end = text + i; return 0; }
        /* Reject overlongs, UTF-16 surrogates and > U+10FFFF. */
        if (extra == 2 && c == 0xE0 && p[i + 1] < 0xA0) { if (end) *end = text + i; return 0; }
        if (extra == 2 && c == 0xED && p[i + 1] >= 0xA0) { if (end) *end = text + i; return 0; }
        if (extra == 3 && c == 0xF0 && p[i + 1] < 0x90) { if (end) *end = text + i; return 0; }
        if (extra == 3 && c == 0xF4 && p[i + 1] > 0x8F) { if (end) *end = text + i; return 0; }
        i += extra + 1;
    }
    if (end) *end = text + n;
    return 1;
}
const char *g_value_get_string(const void *value_p)
{
    const FakeValue *value = (const FakeValue *)value_p;
    return value ? value->text : NULL;
}
void *gdk_content_provider_new_typed(size_t type, ...)
{
    if (type != (size_t)64) return NULL;
    va_list args;
    va_start(args, type);
    const char *text = va_arg(args, const char *);
    va_end(args);
    FakeWidget *provider = make_widget(24, text ? text : "");
    if (provider) provider->floating = 0;
    return provider;
}
void *gtk_drag_source_new(void) { return make_widget(22, NULL); }
void *gtk_widget_paintable_new(void *p)
{
    FakeWidget *widget = (FakeWidget *)p;
    if (!widget || !widget->alive) abort();
    if (getenv("BABET_FAKE_GTK_DND_FAIL_ICON")) return NULL;
    FakeWidget *paintable = make_widget(25, NULL);
    if (paintable) {
        paintable->floating = 0;
        paintable->paintable_widget = widget;
        log_line("widget-paintable:", widget->text);
    }
    return paintable;
}
void gtk_drag_source_set_icon(void *p, void *icon_p, int x, int y)
{
    FakeWidget *source = (FakeWidget *)p;
    FakeWidget *icon = (FakeWidget *)icon_p;
    if (!source || !source->alive || source->kind != 22) abort();
    if (!icon || !icon->alive || icon->kind != 25 || icon->floating) abort();
    if (x != 10 || y != 10) abort();
    ++icon->refs;
    if (source->dnd_icon && --source->dnd_icon->refs == 0)
        destroy_widget(source->dnd_icon);
    source->dnd_icon = icon;
}
void gtk_drag_source_set_actions(void *p, unsigned int actions)
{
    FakeWidget *source = (FakeWidget *)p;
    if (!source || !source->alive || source->kind != 22) abort();
    source->dnd_actions = actions;
}
void gtk_drag_source_set_content(void *p, void *content_p)
{
    FakeWidget *source = (FakeWidget *)p;
    FakeWidget *content = (FakeWidget *)content_p;
    if (!source || !source->alive || source->kind != 22) abort();
    if (content && (!content->alive || content->kind != 24)) abort();
    if (content) ++content->refs;
    if (source->dnd_content && source->dnd_content->alive && --source->dnd_content->refs == 0)
        destroy_widget(source->dnd_content);
    source->dnd_content = content;
}
void *gtk_drop_target_new(size_t type, unsigned int actions)
{
    if (type != (size_t)64) return NULL;
    FakeWidget *target = make_widget(23, NULL);
    if (target) target->dnd_actions = actions;
    return target;
}
void gtk_drop_target_set_preload(void *p, int preload)
{
    FakeWidget *target = (FakeWidget *)p;
    if (!target || !target->alive || target->kind != 23) abort();
    target->dnd_preload = preload;
}
void gtk_drop_target_set_actions(void *p, unsigned int actions)
{
    FakeWidget *target = (FakeWidget *)p;
    if (!target || !target->alive || target->kind != 23) abort();
    target->dnd_actions = actions;
    log_line("drop-actions:", actions ? "move" : "none");
}
void gtk_drop_target_reject(void *p)
{
    FakeWidget *target = (FakeWidget *)p;
    if (!target || !target->alive || target->kind != 23) abort();
    /* Real GTK accesses its drop again after ::drop returns. */
    if (target->dnd_in_drop) abort();
    target->dnd_active = 0;
    target->dnd_value.text = NULL;
    log_line("drop-reject-current", NULL);
}
const void *gtk_drop_target_get_value(void *p)
{
    FakeWidget *target = (FakeWidget *)p;
    if (!target || !target->alive || target->kind != 23 || (!target->dnd_value.text && !target->dnd_value.files))
        return NULL;
    return &target->dnd_value;
}
void *gtk_drop_target_get_drop(void *p)
{
    FakeWidget *target=(FakeWidget*)p;
    if (!target || !target->alive || target->kind != 23 || !target->dnd_active) return NULL;
    return target->dnd_external ? &fake_external_drop : target;
}
void *gdk_drop_get_drag(void *p)
{
    FakeWidget *target=(FakeWidget*)p;
    return target ? target->dnd_source : NULL;
}
unsigned int gdk_drop_get_actions(void *p)
{
    FakeWidget *target=(FakeWidget*)p;
    if (!target) return 0U;
    if (target->dnd_source) return target->dnd_source->dnd_actions;
    /* External drop: actions offered by the other application. */
    const char *offered = getenv("BABET_FAKE_GTK_DROP_SOURCE_ACTIONS");
    return offered ? (unsigned int)strtoul(offered, NULL, 0) : 7U;
}
unsigned int gdk_drag_get_selected_action(void *p)
{
    FakeWidget *source=(FakeWidget*)p;
    return source ? source->selected_action : 0U;
}
void *gtk_gesture_single_get_current_sequence(void *gesture)
{ (void)gesture; return NULL; } /* mouse events have no touch sequence */
void *gtk_gesture_get_last_event(void *gesture, void *sequence)
{ (void)sequence; return gesture; } /* synthetic event token */
int gdk_event_get_position(void *event, double *x, double *y)
{
    FakeWidget *gesture = (FakeWidget *)event;
    if (!gesture || !gesture->alive || gesture->kind != 21) abort();
    *x = gesture->drag_event_x;
    *y = gesture->drag_event_y;
    return 1;
}
void gtk_widget_set_size_request(void *p, int width, int height)
{ FakeWidget *w = (FakeWidget *)p; w->width = width; w->height = height; }


typedef struct FakePoint { float x; float y; } FakePoint;
void gtk_widget_set_cursor_from_name(void *p, const char *name) { (void)p; log_line("cursor:", name ? name : ""); }
void gtk_widget_set_tooltip_text(void *p, const char *text) { (void)p; log_line("tooltip:", text ? text : ""); }
int gtk_widget_grab_focus(void *p)
{
    FakeWidget *target=(FakeWidget*)p;
    for (size_t i=0;i<widget_count;++i) if (widgets[i]) widgets[i]->has_focus=0;
    if (!target || !target->alive) return 0;
    target->has_focus=1; return 1;
}
int gtk_widget_has_focus(void *p) { FakeWidget *w=(FakeWidget*)p; return w && w->has_focus; }
int gtk_widget_get_width(void *p) { return ((FakeWidget*)p)->width; }
int gtk_widget_get_height(void *p) { return ((FakeWidget*)p)->height; }
static void fake_absolute_position(FakeWidget *w, double *x, double *y)
{
    *x=0.0; *y=0.0;
    for (; w; w=w->parent) { *x += w->pos_x; *y += w->pos_y; }
}
int gtk_widget_compute_point(void *p, void *target_p, const FakePoint *in, FakePoint *out)
{
    FakeWidget *w=(FakeWidget*)p, *target=(FakeWidget*)target_p;
    if (!w || !target || !in || !out) return 0;
    FakeWidget *a=w, *b=target;
    while (a && a->parent) a=a->parent;
    while (b && b->parent) b=b->parent;
    if (a != b) return 0;
    double wx,wy,tx,ty; fake_absolute_position(w,&wx,&wy); fake_absolute_position(target,&tx,&ty);
    out->x=(float)(in->x + wx - tx); out->y=(float)(in->y + wy - ty); return 1;
}
static FakeWidget *fake_pick_widget(FakeWidget *root, double x, double y)
{
    if (!root || !root->alive) return NULL;
    /* Walk fixture children from newest to oldest to approximate GTK stacking. */
    for (size_t i = widget_count; i > 0; --i) {
        FakeWidget *child = widgets[i - 1];
        if (!child || !child->alive || child->parent != root) continue;
        const int width = child->width > 0 ? child->width : 0;
        const int height = child->height > 0 ? child->height : 0;
        if (width == 0 || height == 0) continue;
        const double local_x = x - child->pos_x;
        const double local_y = y - child->pos_y;
        if (local_x < 0.0 || local_y < 0.0 || local_x >= width || local_y >= height) continue;
        FakeWidget *deeper = fake_pick_widget(child, local_x, local_y);
        return deeper ? deeper : child;
    }
    return root;
}
void *gtk_widget_pick(void *p, double x, double y, unsigned int flags)
{
    (void)flags;
    return fake_pick_widget((FakeWidget*)p, x, y);
}
void gtk_widget_set_halign(void *p, int align) { ((FakeWidget*)p)->halign=align; }
void gtk_widget_set_valign(void *p, int align) { ((FakeWidget*)p)->valign=align; }
void gtk_widget_set_parent(void *child_p, void *parent_p)
{
    FakeWidget *child=(FakeWidget*)child_p,*parent=(FakeWidget*)parent_p;
    if (!child || !parent || child->parent) abort();
    child->parent=parent; ++child->refs; log_line("widget-parent:set:", child->text);
}
void gtk_widget_unparent(void *p)
{
    FakeWidget *child=(FakeWidget*)p;
    if (!child || !child->parent) return;
    log_line("widget-parent:clear:", child->text); child->parent=NULL; if (--child->refs==0) destroy_widget(child);
}
void *gtk_event_controller_motion_new(void) { return make_widget(30, NULL); }
void *gtk_event_controller_key_new(void) { return make_widget(31, NULL); }
unsigned int gtk_event_controller_get_current_event_state(void *p)
{
    FakeWidget *w=(FakeWidget*)p; return w ? w->event_state : 0U;
}
void gtk_event_controller_set_propagation_phase(void *p, int phase)
{
    FakeWidget *w=(FakeWidget*)p;
    if (!w) return;
    w->propagation_phase=phase;
    char buffer[32]; snprintf(buffer, sizeof(buffer), "%d", phase);
    log_line("controller-phase:", buffer);
}
const char *gdk_keyval_name(unsigned int keyval)
{
    if (keyval == 0xff1bU) return "Escape";
    if (keyval == (unsigned int)'1') return "1";
    return "Key";
}
void *gtk_label_new(const char *text) { return make_widget(3, text); }
void gtk_label_set_text(void *p, const char *text)
{
    FakeWidget *w = (FakeWidget *)p;
    if (!w || !w->alive) return;
    set_text(w, text);
    log_line("label:", text);
    char state[96];
    snprintf(state, sizeof(state), "wrap=%d,mode=%d,xalign=%.3f",
             w->label_wrap, w->label_wrap_mode, (double)w->label_xalign);
    log_line("label-state:", state);
}
void gtk_label_set_wrap(void *p, int wrap)
{
    FakeWidget *w = (FakeWidget *)p;
    if (!w || !w->alive) return;
    w->label_wrap = wrap != 0;
    log_line("label-wrap:", w->label_wrap ? "true" : "false");
}
void gtk_label_set_wrap_mode(void *p, int mode)
{
    FakeWidget *w = (FakeWidget *)p;
    if (!w || !w->alive) return;
    w->label_wrap_mode = mode;
    char buffer[32]; snprintf(buffer, sizeof(buffer), "%d", mode);
    log_line("label-wrap-mode:", buffer);
}
void gtk_label_set_xalign(void *p, float alignment)
{
    FakeWidget *w = (FakeWidget *)p;
    if (!w || !w->alive) return;
    w->label_xalign = alignment;
    char buffer[32]; snprintf(buffer, sizeof(buffer), "%.3f", (double)alignment);
    log_line("label-xalign:", buffer);
}
void *gtk_button_new_with_label(const char *text) { return make_widget(4, text); }
void gtk_button_set_label(void *p, const char *text)
{
    FakeWidget *w = (FakeWidget *)p;
    if (!w || !w->alive) return;
    set_text(w, text);
}

void *gtk_image_new_from_icon_name(const char *name) { return make_widget(27, name ? name : ""); }
void gtk_image_set_from_icon_name(void *p, const char *name) { set_text((FakeWidget*)p, name ? name : ""); }
void gtk_button_set_icon_name(void *p, const char *name) { set_text((FakeWidget*)p, name ? name : ""); }
void *gtk_menu_button_new(void) { return make_widget(28, ""); }
void gtk_menu_button_set_label(void *p, const char *label) { set_text((FakeWidget*)p, label ? label : ""); }
void gtk_menu_button_set_icon_name(void *p, const char *name) { set_text((FakeWidget*)p, name ? name : ""); }
void gtk_menu_button_set_popover(void *p, void *popover_p)
{
    FakeWidget *button=(FakeWidget*)p,*popover=(FakeWidget*)popover_p;
    fake_replace_parented_child(button, &button->attached_popover, popover);
}
void gtk_menu_button_popup(void *p) { (void)p; log_line("menu-popup", NULL); }
void gtk_menu_button_popdown(void *p) { (void)p; log_line("menu-popdown", NULL); }
void *gtk_popover_new(void) { return make_widget(29, ""); }
void gtk_popover_set_child(void *p, void *c) { FakeWidget *w=(FakeWidget*)p; fake_replace_parented_child(w, &w->paned_child[0], (FakeWidget*)c); }
void gtk_popover_set_has_arrow(void *p, int v) { (void)p; (void)v; }
void gtk_popover_set_autohide(void *p, int v) { (void)p; (void)v; }
void gtk_popover_set_position(void *p, int v) { ((FakeWidget*)p)->position=v; }
typedef struct FakeRectangle { int x,y,width,height; } FakeRectangle;
void gtk_popover_set_pointing_to(void *p, const FakeRectangle *r) { (void)p; if (!r) abort(); log_line("popover-point", NULL); }
void gtk_popover_popup(void *p) { (void)p; log_line("popover-popup", NULL); }
void gtk_popover_popdown(void *p) { (void)p; log_line("popover-popdown", NULL); }
void gtk_popover_present(void *p) { (void)p; log_line("popover-present", NULL); }
void *gtk_entry_new(void) { return make_widget(5, ""); }
void gtk_entry_set_placeholder_text(void *p, const char *text)
{ (void)p; log_line("placeholder:", text); }
void gtk_editable_set_text(void *p, const char *text)
{
    FakeWidget *w = (FakeWidget *)p;
    if (!w || !w->alive) abort();

    /* Match the observable GtkEntry/GtkEditable behavior exercised against
     * real GTK 4.14: replacing text is implemented as deletion followed by
     * insertion, so "changed" may expose an intermediate empty value. Even a
     * same-text replacement can therefore emit both notifications. Babet must
     * coalesce this native burst in its public setText() contract. */
    if (w->text[0] != '\0') {
        set_text(w, "");
        log_line("entry-native-changed:", w->text);
        if (w->changed_cb) as_widget_signal(w->changed_cb)(w, w->changed_data);
        if (!w->alive) abort();
    }
    if (text[0] != '\0') {
        set_text(w, text);
        log_line("entry-native-changed:", w->text);
        if (w->changed_cb) as_widget_signal(w->changed_cb)(w, w->changed_data);
        if (!w->alive) abort();
    }
    log_line("entry-after-change:", w->text);
}
const char *gtk_editable_get_text(void *p)
{ return ((FakeWidget *)p)->text; }
void gtk_editable_set_editable(void *p, int editable)
{
    ((FakeWidget *)p)->editable = editable;
    log_line("editable:", editable ? "true" : "false");
}
void *gtk_spin_button_new_with_range(double minimum, double maximum, double step)
{
    FakeWidget *w = make_widget(8, NULL);
    if (!w) return NULL;
    w->minimum = minimum; w->maximum = maximum; w->step = step; w->value = minimum;
    return w;
}
double gtk_spin_button_get_value(void *p)
{
    FakeWidget *w = (FakeWidget *)p;
    return w ? w->value : 0.0;
}
void gtk_spin_button_set_value(void *p, double value)
{
    FakeWidget *w = (FakeWidget *)p;
    if (!w || !w->alive) abort();
    if (value < w->minimum) value = w->minimum;
    if (value > w->maximum) value = w->maximum;
    if (w->value == value) return;
    w->value = value;
    if (w->changed_cb) as_widget_signal(w->changed_cb)(w, w->changed_data);
    if (!w->alive) abort();
    log_line("spin-after-change", NULL);
}
void gtk_spin_button_set_digits(void *p, unsigned int digits)
{
    ((FakeWidget *)p)->digits = digits;
}
void gtk_spin_button_set_numeric(void *p, int numeric)
{
    ((FakeWidget *)p)->numeric = numeric;
}

void *g_date_time_new_local(int year, int month, int day, int hour, int minute, double seconds)
{
    (void)hour; (void)minute; (void)seconds;
    FakeDateTime *date = (FakeDateTime *)malloc(sizeof(*date));
    if (!date) return NULL;
    date->year = year; date->month = month; date->day = day;
    return date;
}
int g_date_time_get_year(void *p) { return ((FakeDateTime *)p)->year; }
int g_date_time_get_month(void *p) { return ((FakeDateTime *)p)->month; }
int g_date_time_get_day_of_month(void *p) { return ((FakeDateTime *)p)->day; }
void g_date_time_unref(void *p) { free(p); }

void *gtk_calendar_new(void) { return make_widget(9, NULL); }
void *gtk_calendar_get_date(void *p)
{
    FakeWidget *w = (FakeWidget *)p;
    return g_date_time_new_local(w->year, w->month, w->day, 12, 0, 0.0);
}
void gtk_calendar_select_day(void *p, void *date_p)
{
    FakeWidget *w = (FakeWidget *)p;
    FakeDateTime *date = (FakeDateTime *)date_p;
    if (!w || !w->alive || !date) abort();
    int changed = w->year != date->year || w->month != date->month || w->day != date->day;
    w->year = date->year; w->month = date->month; w->day = date->day;
    if (changed && w->changed_cb) as_widget_signal(w->changed_cb)(w, w->changed_data);
    if (!w->alive) abort();
    log_line("calendar-after-change", NULL);
}
void gtk_calendar_mark_day(void *p, unsigned int day)
{
    FakeWidget *w = (FakeWidget *)p;
    if (!w || !w->alive || day < 1 || day > 31) abort();
    w->calendar_marks[day] = 1;
    char value[16];
    snprintf(value, sizeof(value), ":%u", day);
    log_line("calendar-mark", value);
}
void gtk_calendar_unmark_day(void *p, unsigned int day)
{
    FakeWidget *w = (FakeWidget *)p;
    if (!w || !w->alive || day < 1 || day > 31) abort();
    w->calendar_marks[day] = 0;
    char value[16];
    snprintf(value, sizeof(value), ":%u", day);
    log_line("calendar-unmark", value);
}
void gtk_calendar_clear_marks(void *p)
{
    FakeWidget *w = (FakeWidget *)p;
    if (!w || !w->alive) abort();
    memset(w->calendar_marks, 0, sizeof(w->calendar_marks));
    log_line("calendar-clear-marks", NULL);
}
void *gtk_drawing_area_new(void) { return make_widget(6, NULL); }
void gtk_drawing_area_set_content_width(void *p, int width)
{ ((FakeWidget *)p)->width = width; }
void gtk_drawing_area_set_content_height(void *p, int height)
{ ((FakeWidget *)p)->height = height; }
void gtk_widget_queue_draw(void *p)
{
    if (in_draw) abort();
    ((FakeWidget *)p)->dirty = 1;
    log_line("queue-draw", NULL);
}
void gtk_widget_set_margin_top(void *p, int value)
{ ((FakeWidget *)p)->margin_top = value; log_line("margin-top", NULL); }
void gtk_widget_set_margin_bottom(void *p, int value)
{ ((FakeWidget *)p)->margin_bottom = value; log_line("margin-bottom", NULL); }
void gtk_widget_set_margin_start(void *p, int value)
{ ((FakeWidget *)p)->margin_start = value; log_line("margin-start", NULL); }
void gtk_widget_set_margin_end(void *p, int value)
{ ((FakeWidget *)p)->margin_end = value; log_line("margin-end", NULL); }
void gtk_widget_set_hexpand(void *p, int value)
{ ((FakeWidget *)p)->hexpand = value; log_line("hexpand:", value ? "true" : "false"); }
void gtk_widget_set_vexpand(void *p, int value)
{ ((FakeWidget *)p)->vexpand = value; log_line("vexpand:", value ? "true" : "false"); }
void gtk_widget_set_visible(void *p, int value)
{ ((FakeWidget *)p)->visible = value; log_line("visible:", value ? "true" : "false"); }
void gtk_widget_set_sensitive(void *p, int value)
{ ((FakeWidget *)p)->sensitive = value; log_line("sensitive:", value ? "true" : "false"); }
void *gtk_css_provider_new(void)
{ return make_widget(11, NULL); }
#ifndef BABET_FAKE_GTK_MISSING_CSS_STRING
void gtk_css_provider_load_from_string(void *p, const char *css)
{
    FakeWidget *provider = (FakeWidget *)p;
    if (!provider || !provider->alive || provider->kind != 11) abort();
    log_line("css-load-string:", css ? css : "");
}
#endif
#ifndef BABET_FAKE_GTK_MISSING_CSS_DATA
void gtk_css_provider_load_from_data(void *p, const char *css, long length)
{
    FakeWidget *provider = (FakeWidget *)p;
    if (!provider || !provider->alive || provider->kind != 11) abort();
    (void)length;
    log_line("css-load-data:", css ? css : "");
}
#endif
void *gdk_display_get_default(void)
{ static int display; return &display; }
void gtk_style_context_add_provider_for_display(void *display, void *provider, unsigned int priority)
{
    if (!display || !provider || priority != 600U) abort();
    log_line("css-provider:add", NULL);
}
void gtk_style_context_remove_provider_for_display(void *display, void *provider)
{
    if (!display || !provider) abort();
    log_line("css-provider:remove", NULL);
}
void gtk_widget_add_css_class(void *p, const char *name)
{
    FakeWidget *w = (FakeWidget *)p;
    if (!w || !w->alive || !name) abort();
    log_line("css-class:add:", name);
}
void gtk_widget_remove_css_class(void *p, const char *name)
{
    FakeWidget *w = (FakeWidget *)p;
    if (!w || !w->alive || !name) abort();
    log_line("css-class:remove:", name);
}
void gtk_drawing_area_set_draw_func(void *p, DrawCallback cb, void *data, DrawNotify notify)
{
    FakeWidget *w = (FakeWidget *)p;
    if (w->draw_notify) w->draw_notify(w->draw_data);
    w->draw_cb = cb; w->draw_data = data; w->draw_notify = notify; w->dirty = 1;
}
void *gtk_gesture_click_new(void)
{
    FakeWidget *gesture = make_widget(10, NULL);
    if (gesture) gesture->gesture_button = 1U;
    return gesture;
}
void gtk_gesture_single_set_button(void *p, unsigned int button)
{
    FakeWidget *gesture = (FakeWidget *)p;
    if (!gesture || !gesture->alive || (gesture->kind != 10 && gesture->kind != 22)) abort();
    gesture->gesture_button = button;
}
unsigned int gtk_gesture_single_get_current_button(void *p)
{
    FakeWidget *gesture = (FakeWidget *)p;
    if (!gesture || !gesture->alive || gesture->kind != 10) abort();
    return gesture->current_button;
}
void gtk_widget_add_controller(void *widget_p, void *controller_p)
{
    FakeWidget *widget = (FakeWidget *)widget_p;
    FakeWidget *controller = (FakeWidget *)controller_p;
    if (!widget || !controller || !widget->alive || !controller->alive || controller->parent) abort();
    controller->parent = widget;
    if (controller->floating) controller->floating = 0;
    else ++controller->refs;
}

static void draw_widget(FakeWidget *w)
{
    w->dirty = 0;
    in_draw = 1;
    log_line("draw-begin", NULL);
#ifdef BABET_TEST_REAL_CAIRO
    if (!FcInit()) abort();
    void *surface = cairo_image_surface_create(0, w->width, w->height); /* ARGB32 */
    void *cr = cairo_create(surface);
    double initial_width = cairo_get_line_width(cr);
    if (cairo_status(cr)) abort();
    w->draw_cb(w, cr, w->width, w->height, w->draw_data);
    if (cairo_status(cr) || cairo_get_line_width(cr) != initial_width) abort();
    const char *path = getenv("BABET_CAIRO_PIXELS");
    if (path) {
        cairo_surface_flush(surface);
        FILE *f = fopen(path, "wb");
        if (!f) abort();
        size_t size = (size_t)cairo_image_surface_get_stride(surface) * (size_t)w->height;
        if (fwrite(cairo_image_surface_get_data(surface), 1, size, f) != size) abort();
        fclose(f);
    }
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    /* This isolated fixture owns every Cairo object in its process; GTK is
     * fake and no font/context/surface is retained across draw_widget calls.
     * Release Cairo's font references BEFORE finalizing Fontconfig. Otherwise
     * the real-Cairo pixel test leaves font caches visible to LeakSanitizer.
     * Never move this global teardown into Babet's real GTK/runtime binding. */
    cairo_debug_reset_static_data();
    FcFini();
    log_line("cairo-font-caches-released", NULL);
#else
    FakeCairo cr = {0, 0};
    w->draw_cb(w, &cr, w->width, w->height, w->draw_data);
    if (cr.depth != 0) abort();
#endif
    log_line("draw-end", NULL);
    in_draw = 0;
}
void *gtk_widget_get_parent(void *p)
{
    FakeWidget *w = (FakeWidget *)p;
    return w ? w->parent : NULL;
}

void *g_object_ref_sink(void *p)
{
    FakeWidget *w = (FakeWidget *)p;
    if (w->floating) w->floating = 0;
    else ++w->refs;
    return p;
}
void g_object_unref(void *p)
{
    FakeWidget *w = (FakeWidget *)p;
    if(!w)return;
    if(!w->alive){if(--w->refs==0)free_widget_storage(w);return;}
    if (--w->refs == 0) destroy_widget(w);
}
unsigned long g_signal_connect_data(void *instance, const char *signal,
                                    FakeCallback cb, void *data,
                                    FakeClosureNotify destroy_notify,
                                    unsigned int flags)
{
    (void)flags;
    FakeWidget *w = (FakeWidget *)instance;
    if (!w || !signal || !cb) return 0;
    const char *fail_signal = getenv("BABET_FAKE_GTK_FAIL_SIGNAL");
    if (fail_signal && strcmp(fail_signal, signal) == 0) return 0;
    if (strcmp(signal, "destroy") == 0) {
        w->destroy_cb = cb; w->destroy_data = data; return 1;
    }
    if (strcmp(signal, "clicked") == 0) {
        w->clicked_cb = cb;
        w->clicked_data = data;
        w->clicked_destroy_notify = destroy_notify;
        return 2;
    }
    if (strcmp(signal, "changed") == 0 || strcmp(signal, "value-changed") == 0 ||
        strcmp(signal, "day-selected") == 0 || strcmp(signal, "toggled") == 0) {
        w->changed_cb = cb; w->changed_data = data;
        w->changed_destroy_notify = destroy_notify; return 3;
    }
    if (strcmp(signal, "activate") == 0) {
        w->activate_cb = cb; w->activate_data = data;
        w->activate_destroy_notify = destroy_notify; return 4;
    }
    if (w->kind == 9) {
        const char *calendar_view_names[] = {
            "next-month", "prev-month", "next-year", "prev-year"
        };
        for (int i = 0; i < 4; ++i) if (strcmp(signal, calendar_view_names[i]) == 0) {
            w->calendar_view_cb[i] = cb;
            w->calendar_view_data[i] = data;
            w->calendar_view_destroy[i] = destroy_notify;
            return (unsigned long)(30 + i);
        }
    }
    if (w->kind == 21) {
        const char *names[] = {"drag-begin", "drag-update", "drag-end"};
        for (int i = 0; i < 3; ++i) if (strcmp(signal, names[i]) == 0) {
            w->drag_cb[i] = cb; w->drag_data[i] = data;
            w->drag_destroy[i] = destroy_notify;
            return (unsigned long)(20 + i);
        }
    }
    if (w->kind == 22) {
        const char *names[] = {"drag-begin", "drag-end", "drag-cancel"};
        for (int i = 0; i < 3; ++i) if (strcmp(signal, names[i]) == 0) {
            w->drag_source_cb[i] = cb; w->drag_source_data[i] = data;
            w->drag_source_destroy[i] = destroy_notify;
            return (unsigned long)(50 + i);
        }
    }
    if (w->kind == 23) {
        const char *names[] = {"enter", "motion", "leave", "drop"};
        for (int i = 0; i < 4; ++i) if (strcmp(signal, names[i]) == 0) {
            w->dnd_cb[i] = cb; w->dnd_data[i] = data;
            w->dnd_destroy[i] = destroy_notify;
            return (unsigned long)(40 + i);
        }
    }
    if (strcmp(signal, "pressed") == 0 && w->kind == 10) {
        w->pressed_cb = cb; w->pressed_data = data;
        w->pressed_destroy_notify = destroy_notify; return 5;
    }
    if (strcmp(signal, "released") == 0 && w->kind == 10) {
        w->released_cb = cb; w->released_data = data;
        w->released_destroy_notify = destroy_notify; w->pointer_full = 1; return 6;
    }
    if (w->kind == 30) {
        const char *names[] = {"enter", "motion", "leave"};
        for (int i=0;i<3;++i) if (strcmp(signal,names[i])==0) {
            w->motion_cb[i]=cb; w->motion_data[i]=data; w->motion_destroy[i]=destroy_notify;
            return (unsigned long)(60+i);
        }
    }
    if (w->kind == 31) {
        const char *names[] = {"key-pressed", "key-released"};
        for (int i=0;i<2;++i) if (strcmp(signal,names[i])==0) {
            w->key_cb[i]=cb; w->key_data[i]=data; w->key_destroy[i]=destroy_notify;
            return (unsigned long)(70+i);
        }
    }
    if (w->kind == 26 && strcmp(signal, "notify::position") == 0) {
        w->position_cb=cb; w->position_data=data; w->position_destroy=destroy_notify; return 80;
    }
    if (w->kind == 1 && strcmp(signal, "close-request") == 0) {
        w->close_request_cb=cb; w->close_request_data=data; w->close_request_destroy=destroy_notify; return 81;
    }
    return 0;
}

/* Opt-in native navigation for the Calendar fixture. Update the date before
   emitting the signal, as GTK does; select_day() never emits these signals.
   Month/year navigation clamps the day (e.g. Jan 31 -> Feb 29 in 2024).
   Model GTK 4.14's navigation without synthesizing day-selected. */
static int calendar_next_event(FakeWidget *w)
{
    const char *events = getenv("BABET_FAKE_GTK_CALENDAR_EVENTS");
    if (!events || !*events) return 0;
    const char *event = events;
    for (unsigned int i = 0; i < w->calendar_event_index; ++i) {
        event = strchr(event, ',');
        if (!event) return 0;
        ++event;
    }
    const char *end = strchr(event, ',');
    const size_t length = end ? (size_t)(end - event) : strlen(event);
    const char *names[] = {"next-month", "prev-month", "next-year", "prev-year"};
    int signal = -1;
    for (int i = 0; i < 4; ++i)
        if (strlen(names[i]) == length && strncmp(event, names[i], length) == 0)
            signal = i;
    if (signal < 0) {
        fputs("invalid fake Calendar navigation event\n", stderr);
        abort();
    }
    ++w->calendar_event_index;
    if (signal == 0 && ++w->month == 13) { w->month = 1; ++w->year; }
    if (signal == 1 && --w->month == 0) { w->month = 12; --w->year; }
    if (signal == 2) ++w->year;
    if (signal == 3) --w->year;
    const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int last = days[w->month - 1];
    if (w->month == 2 && w->year % 4 == 0 &&
        (w->year % 100 != 0 || w->year % 400 == 0)) ++last;
    if (w->day > last) w->day = last;
    char value[96];
    snprintf(value, sizeof(value), "%s:%04d-%02d-%02d", names[signal],
             w->year, w->month, w->day);
    log_line("calendar-view-event:", value);
    /* GObject pins the instance during signal emission. In particular, the
       callback may close its window and release every other native owner. */
    g_object_ref_sink(w);
    if (w->calendar_view_cb[signal])
        as_widget_signal(w->calendar_view_cb[signal])(w, w->calendar_view_data[signal]);
    unsigned long marks = 0;
    for (unsigned int day = 1; day <= 31; ++day)
        if (w->calendar_marks[day]) marks |= 1UL << (day - 1);
    snprintf(value, sizeof(value), "%08lx", marks);
    log_line("calendar-marks-after-view:", value);
    g_object_unref(w);
    return 1;
}

/* Native GTK pins widgets while propagating an event and owns a GValue copy
   for the transfer. Do the same: Lua callbacks may close a window, detach a
   widget, disable the source or replace its provider at any phase. */
static void dnd_pin(FakeWidget **pins, size_t *count, FakeWidget *w)
{
    if (!w || w->kind == 1) return; /* fake windows explicitly destroy on close */
    for (size_t i = 0; i < *count; ++i) if (pins[i] == w) return;
    if (*count == MAX_WIDGETS) abort();
    ++w->refs;
    pins[(*count)++] = w;
}
static void dnd_pin_path(FakeWidget **pins, size_t *count, FakeWidget *w)
{
    for (; w && w->kind != 1; w = w->parent) dnd_pin(pins, count, w);
}
static int dnd_rooted(FakeWidget *w)
{
    for (; w; w = w->parent) if (w->kind == 1) return 1;
    return 0;
}

static unsigned int fake_pick_action(unsigned int actions)
{
    if (actions & 2U) return 2U;
    if (actions & 1U) return 1U;
    if (actions & 4U) return 4U;
    return 0U;
}
static const char *fake_action_name(unsigned int action)
{
    if (action == 1U) return "copy";
    if (action == 2U) return "move";
    if (action == 4U) return "link";
    return "none";
}
static int fake_dnd_gesture(FakeWidget *source)
{
    const char *limit_text = getenv("BABET_FAKE_GTK_DND_GESTURES");
    const int limit = limit_text ? atoi(limit_text) : 1;
    if (source->pressed >= limit || !source->dnd_content || source->dnd_actions == 0U)
        return 0;
    FakeWidget *hit = NULL;
    const char *hit_text = getenv("BABET_FAKE_GTK_DND_HIT");
    for (size_t i = 0; i < widget_count; ++i) {
        FakeWidget *w = widgets[i];
        if (!w || !w->alive) continue;
        if (hit_text ? (w->kind == 3 && strcmp(w->text, hit_text) == 0)
                     : (w->kind == 23 && w->parent)) {
            hit = hit_text ? w : w->parent;
            break;
        }
    }
    if (!hit) return 0;
    ++source->pressed;
    source->selected_action = 0U;
    if (source->drag_source_cb[0])
        as_drag_source_begin_signal(source->drag_source_cb[0])(
            source, source, source->drag_source_data[0]);
    if (!source->alive) return 1;
    /* GTK lets drag-begin replace a stale/empty image before rendering it. */
    if (!source->dnd_icon || !source->dnd_icon->alive ||
        !source->dnd_icon->paintable_widget || !source->dnd_icon->paintable_widget->alive) {
        fputs("missing widget drag icon: payload would be visible\n", stderr);
        abort();
    }
    log_line("dnd-icon-widget:", source->dnd_icon->paintable_widget->text);
    FakeWidget *pins[MAX_WIDGETS], *targets[MAX_WIDGETS];
    size_t pin_count = 0, target_count = 0;
    dnd_pin_path(pins, &pin_count, source);
    dnd_pin_path(pins, &pin_count, hit);
    /* Descendant first: a disabled inner controller must not swallow the
       DROP_START intended for an outer target. */
    for (FakeWidget *w = hit; w; w = w->parent) {
        for (size_t i = 0; i < widget_count; ++i) {
            FakeWidget *t = widgets[i];
            if (t && t->kind == 23 && t->parent == w) {
                dnd_pin(pins, &pin_count, t);
                targets[target_count++] = t;
            }
        }
    }
    char *payload = (char *)malloc(strlen(source->dnd_content->text) + 1);
    if (!payload) abort();
    strcpy(payload, source->dnd_content->text);
    const int delayed = getenv("BABET_FAKE_GTK_DND_DELAYED") != NULL;
    for (size_t n = target_count; n > 0; --n) {
        FakeWidget *t = targets[n - 1];
        t->dnd_active = (t->dnd_actions & source->dnd_actions) != 0U && dnd_rooted(t);
        t->dnd_source = source;
        { const char *mods=getenv("BABET_FAKE_GTK_DND_MODIFIERS"); t->event_state=mods ? (unsigned int)strtoul(mods,NULL,0) : 0U; }
        if (!t->dnd_active) continue;
        t->dnd_value.text = t->dnd_preload && !delayed ? payload : NULL;
        if (t->dnd_cb[0]) {
            const unsigned int action = as_drop_motion_signal(t->dnd_cb[0])(
                t, 8.0, 12.0, t->dnd_data[0]);
            /* GTK would pass a cleared GdkDrop to gtk_drop_status(). */
            if (action && !t->dnd_active) abort();
            const unsigned int allowed = t->dnd_actions & source->dnd_actions;
            // GTK falls back to a mutually supported action when the preferred
            // hover action is unavailable at the source. Zero still refuses.
            const unsigned int chosen = action ? fake_pick_action(
                (action & allowed) ? (action & allowed) : allowed) : 0U;
            if (chosen) source->selected_action = chosen;
            log_line("dnd-hover:enter:", fake_action_name(chosen));
        }
    }
    int motion_accept = 0;
    for (size_t n = 0; n < target_count; ++n) {
        FakeWidget *t = targets[n];
        if (t->dnd_active && dnd_rooted(t) && t->dnd_cb[1]) {
            const unsigned int action = as_drop_motion_signal(t->dnd_cb[1])(
                t, 9.0, 24.0, t->dnd_data[1]);
            if (action && !t->dnd_active) abort();
            const unsigned int allowed = t->dnd_actions & source->dnd_actions;
            // GTK falls back to a mutually supported action when the preferred
            // hover action is unavailable at the source. Zero still refuses.
            const unsigned int chosen = action ? fake_pick_action(
                (action & allowed) ? (action & allowed) : allowed) : 0U;
            if (chosen) source->selected_action = chosen;
            log_line("dnd-hover:motion:", fake_action_name(chosen));
            if (chosen != 0U) motion_accept = (int)chosen;
        }
    }
    /* A parent's accepted hover can allow DROP_START to reach a child that
       refused hover feedback. Only native rejection makes that child transparent. */
    int delivered = 0, accepted = 0;
    if (motion_accept) source->selected_action = (unsigned int)motion_accept;
    if (!getenv("BABET_FAKE_GTK_DND_CANCEL") && motion_accept) {
        for (size_t n = 0; n < target_count; ++n) {
            FakeWidget *t = targets[n];
            if (!t->dnd_active || !dnd_rooted(t)) continue;
            t->dnd_value.text = payload;
            t->dnd_in_drop = 1;
            if (t->dnd_cb[3])
                accepted = as_drop_signal(t->dnd_cb[3])(
                    t, &t->dnd_value, 9.0, 24.0, t->dnd_data[3]);
            t->dnd_in_drop = 0;
            accepted = accepted && fake_pick_action(t->dnd_actions & source->dnd_actions) != 0U;
            t->dnd_active = 0;
            t->dnd_value.text = NULL;
            delivered = 1;
            /* GtkDropTarget consumes DROP_START even when ::drop returns FALSE. */
            break;
        }
    }
    for (size_t n = 0; n < target_count; ++n) {
        FakeWidget *t = targets[n];
        // A completed drop is not a pointer crossing: GTK need not emit leave.
        if (!delivered && dnd_rooted(t) && t->dnd_cb[2])
            as_drop_leave_signal(t->dnd_cb[2])(t, t->dnd_data[2]);
        t->dnd_active = 0;
        t->dnd_value.text = NULL;
    }
    log_line(accepted ? "dnd-complete:" : delivered ? "dnd-rejected:drop:" : "dnd-cancelled:", payload);
    // Reproduce GTK 4.14/X11: a refused local drop may still emit a finished
    // MOVE at the source. Babet must veto delete_data using the local result.
    const int finished_on_reject = delivered && getenv("BABET_FAKE_GTK_DND_FINISHED_ON_REJECT");
    if (!accepted && !finished_on_reject && source->drag_source_cb[2])
        (void)as_drag_source_cancel_signal(source->drag_source_cb[2])(
            source, source, 1, source->drag_source_data[2]);
    if (source->drag_source_cb[1])
        as_drag_source_end_signal(source->drag_source_cb[1])(
            source, source, (accepted || finished_on_reject) && motion_accept == 2, source->drag_source_data[1]);
    free(payload);
    while (pin_count) g_object_unref(pins[--pin_count]);
    return 1;
}


#include "fake_gtk4_files.inc"
#include "fake_gtk4_rich_text.inc"

int g_main_context_iteration(void *context, int may_block)
{
    (void)context; (void)may_block;
    if (file_complete_one()) return 1;
    if (getenv("BABET_FAKE_GTK_DROP_FILES") && rich_emit_files()) return 1;
    /* Calendar events precede the fixture's final button, even when the Lua
       view callback has been removed. The button can then assert exact counts. */
    for (size_t i = 0; i < widget_count; ++i) {
        FakeWidget *w = widgets[i];
        if (w && w->alive && w->kind == 9 && w->parent && calendar_next_event(w))
            return 1;
    }
    for (size_t i = 0; i < widget_count; ++i) {
        FakeWidget *w = widgets[i];
        if (w && w->alive && w->kind == 6 && w->parent && w->dirty && w->draw_cb) {
            draw_widget(w);
            return 1;
        }
    }
    if (getenv("BABET_FAKE_GTK_DESKTOP_EVENTS")) {
        int emitted = 0;
        for (size_t i = 0; i < widget_count; ++i) {
            FakeWidget *w = widgets[i];
            if (!w || !w->alive || w->desktop_emitted) continue;
            if (w->kind == 10 && w->pointer_full && w->parent) {
                w->desktop_emitted = 1; w->current_button = 3U; w->event_state = 4U;
                if (w->pressed_cb) as_pressed_signal(w->pressed_cb)(w, 1, 12.0, 18.0, w->pressed_data);
                if (w->alive && w->released_cb) as_pressed_signal(w->released_cb)(w, 1, 12.0, 18.0, w->released_data);
                if (w->alive) w->current_button = 0U;
                emitted = 1;
            } else if (w->kind == 30 && w->parent) {
                w->desktop_emitted = 1; w->event_state = 4U;
                if (w->motion_cb[0]) as_motion_signal(w->motion_cb[0])(w, 2.0, 3.0, w->motion_data[0]);
                if (w->alive && w->motion_cb[1]) as_motion_signal(w->motion_cb[1])(w, 4.0, 5.0, w->motion_data[1]);
                if (w->alive && w->motion_cb[2]) as_leave_signal(w->motion_cb[2])(w, w->motion_data[2]);
                emitted = 1;
            } else if (w->kind == 31 && w->parent) {
                w->desktop_emitted = 1;
                if (w->key_cb[0]) {
                    const int consumed = as_key_pressed_signal(w->key_cb[0])(
                        w, 0xff1bU, 9U, 4U, w->key_data[0]);
                    log_line("key-consumed:", consumed ? "1" : "0");
                }
                if (w->alive && w->key_cb[1]) as_key_released_signal(w->key_cb[1])(
                    w, 0xff1bU, 9U, 4U, w->key_data[1]);
                emitted = 1;
            }
        }
        for (size_t i = 0; i < widget_count; ++i) {
            FakeWidget *w = widgets[i];
            if (w && w->alive && w->kind == 1 && !w->desktop_emitted && w->close_request_cb) {
                w->desktop_emitted = 1;
                ++w->refs; /* as GTK does for the duration of the emission */
                const int stop = emit_close_request(w);
                log_line("close-request-blocked:", stop ? "1" : "0");
                if (!stop && w->alive) destroy_widget(w);
                g_object_unref(w);
                emitted = 1;
            }
        }
        if (emitted) return 1;
    }
    for (size_t i = 0; i < widget_count; ++i) {
        FakeWidget *w = widgets[i];
        if (w && w->alive && w->kind == 21 && w->parent && !w->pressed && w->drag_cb[0]) {
            w->pressed = 1;
            /* GTK's native offsets change when the gesture's widget moves.
               Synthetic local offsets are deliberately wrong after the first
               update, while last-event surface positions remain correct. */
            const double local_x[] = {4.0, 25.5, 0.0, 0.0};
            const double local_y[] = {9.0, -12.0, 0.0, 0.0};
            const double surface_x[] = {100.0, 125.5, 150.5, 150.5};
            const double surface_y[] = {100.0, 88.0, 80.0, 80.0};
            const int phase_idx[] = {0, 1, 1, 2};
            for (int phase = 0; phase < 4; ++phase) {
                if (widgets[i] != w || !w->alive) break;
                w->drag_event_x = surface_x[phase];
                w->drag_event_y = surface_y[phase];
                const int signal = phase_idx[phase];
                if (w->drag_cb[signal]) {
                    DragSignal cb = as_drag_signal(w->drag_cb[signal]);
                    cb(w, local_x[phase], local_y[phase], w->drag_data[signal]);
                }
            }
            return 1;
        }
        if (w && w->alive && w->kind == 22 && w->parent &&
            fake_dnd_gesture(w))
            return 1;
        if (w && w->alive && w->kind == 10 && w->parent && !w->pointer_full &&
            w->pressed < (w->parent->kind == 15 ? 4 : 2) && w->pressed_cb) {
            ++w->pressed;
            w->current_button = 1U;
            PressedSignal cb = as_pressed_signal(w->pressed_cb);
            cb(w, w->pressed, 42.5, 73.25, w->pressed_data);
            if (w->alive) w->current_button = 0U;
            return 1;
        }
        if (w && w->alive && w->kind == 5 && !w->activated && w->activate_cb) {
            w->activated = 1;
            WidgetSignal cb = as_widget_signal(w->activate_cb);
            cb(w, w->activate_data);
            return 1;
        }
        if (w && w->alive && w->kind == 4 && !w->clicked && w->clicked_cb) {
            w->clicked = 1;
            WidgetSignal cb = as_widget_signal(w->clicked_cb);
            cb(w, w->clicked_data);
            return 1;
        }
    }
    return 1;
}
unsigned int g_timeout_add(unsigned int milliseconds, FakeSourceCallback cb, void *data)
{ (void)milliseconds; (void)cb; (void)data; return next_source_id++; }
int g_source_remove(unsigned int source_id) { return source_id != 0; }

/* Separate selection owners let the regression distinguish local and foreign data. */
static int clipboard_mask = -1;
static int cleared_clipboards;
static int fake_clipboards[2];
void *gdk_display_get_clipboard(void *d) { (void)d; return &fake_clipboards[0]; }
void *gdk_display_get_primary_clipboard(void *d) { (void)d; return &fake_clipboards[1]; }
int gdk_clipboard_is_local(void *clip)
{
    const char *setting = getenv("BABET_FAKE_GTK_CLIPBOARD_MASK");
    if (clipboard_mask < 0) clipboard_mask = setting ? atoi(setting) : 0;
    return (clipboard_mask & (clip == &fake_clipboards[0] ? 1 : 2)) != 0;
}
void *gdk_clipboard_get_content(void *clip)
{
    int mask = clip == &fake_clipboards[0] ? 1 : 2;
    return gdk_clipboard_is_local(clip) && !(cleared_clipboards & mask) ? clip : NULL;
}
int gdk_clipboard_set_content(void *clip, void *content)
{
    int mask = clip == &fake_clipboards[0] ? 1 : 2;
    if (!gdk_clipboard_is_local(clip) || content) abort();
    cleared_clipboards |= mask;  /* GTK can retain ownership after clearing. */
    log_line("clear-selection:", mask == 1 ? "clipboard" : "primary");
    return 1;
}
