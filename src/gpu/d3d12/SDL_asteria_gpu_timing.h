/* Opt-in diagnostic extension included in the Asteria SDL D3D12 backend.
   Query data is resolved before submit and read only after its existing fence.
   No extra wait, flush, native handle export or rendering-path change. */
static const char *ASTERIA_TimingPath(void)
{
    // Keep the legacy hint only when the new environment key is absent.
    const char *key = SDL_getenv("BLOCKS_GPU_TIMINGS_CSV") && !SDL_getenv("ASTERIA_GPU_TIMINGS_CSV")
        ? "BLOCKS_GPU_TIMINGS_CSV" : "ASTERIA_GPU_TIMINGS_CSV";
    return SDL_GetHint(key);
}

static bool ASTERIA_TimingMarker(D3D12CommandBuffer *cb, const char *text)
{
    static const IID query_iid = {0x0d9658ae,0xed45,0x469e,{0xa6,0x1d,0x97,0x0e,0xc5,0x83,0xca,0xb4}};
    static const char frame_prefix[] = "asteria.frame.";
    static const char gpu_prefix[] = "asteria.gpu.";
    const size_t frame_len = sizeof(frame_prefix) - 1;
    const size_t gpu_len = sizeof(gpu_prefix) - 1;
    if (SDL_strncmp(text, frame_prefix, frame_len) == 0) {
        SDL_strlcpy(cb->asteriaTimingFrame, text + frame_len, sizeof(cb->asteriaTimingFrame));
        return true;
    }
    if (SDL_strncmp(text, gpu_prefix, gpu_len) != 0 || !ASTERIA_TimingPath()) return false;
    if (cb->asteriaTimingFailed || cb->asteriaTimingOverflow) return true;
    if (cb->asteriaTimingCount == 64) {
        cb->asteriaTimingOverflow = true;
        SDL_LogWarn(SDL_LOG_CATEGORY_GPU, "GPU timestamp capacity exceeded; rejecting incomplete frame");
        return true;
    }
    if (!cb->asteriaTimingHeap) {
        D3D12_QUERY_HEAP_DESC query = {0};
        D3D12_HEAP_PROPERTIES heap = {0};
        D3D12_RESOURCE_DESC buffer = {0};
        query.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP; query.Count = 64;
        heap.Type = D3D12_HEAP_TYPE_READBACK;
        buffer.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        buffer.Width = 64 * sizeof(Uint64); buffer.Height = 1;
        buffer.DepthOrArraySize = buffer.MipLevels = 1;
        buffer.SampleDesc.Count = 1; buffer.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        if (FAILED(ID3D12Device_CreateQueryHeap(cb->renderer->device, &query, D3D_GUID(query_iid), (void **)&cb->asteriaTimingHeap)) ||
            FAILED(ID3D12Device_CreateCommittedResource(cb->renderer->device, &heap, D3D12_HEAP_FLAG_NONE,
                &buffer, D3D12_RESOURCE_STATE_COPY_DEST, NULL, D3D_GUID(D3D_IID_ID3D12Resource), (void **)&cb->asteriaTimingReadback))) {
            cb->asteriaTimingFailed = true;
            SDL_LogWarn(SDL_LOG_CATEGORY_GPU, "GPU timestamp diagnostics unavailable");
            return true;
        }
    }
    SDL_strlcpy(cb->asteriaTimingNames[cb->asteriaTimingCount], text + gpu_len, sizeof(cb->asteriaTimingNames[0]));
    ID3D12GraphicsCommandList_EndQuery(cb->graphicsCommandList, cb->asteriaTimingHeap,
        D3D12_QUERY_TYPE_TIMESTAMP, cb->asteriaTimingCount++);
    return true;
}
static void ASTERIA_TimingResolve(D3D12CommandBuffer *cb)
{
    if (!cb->asteriaTimingCount) return;
    cb->asteriaTimingSerial = ++cb->renderer->asteriaTimingNext;
    ID3D12GraphicsCommandList_ResolveQueryData(cb->graphicsCommandList, cb->asteriaTimingHeap,
        D3D12_QUERY_TYPE_TIMESTAMP, 0, cb->asteriaTimingCount, cb->asteriaTimingReadback, 0);
}
static void ASTERIA_TimingComplete(D3D12CommandBuffer *cb, bool cancel)
{
    D3D12Renderer *r = cb->renderer;
    Uint64 frequency = 0, *ticks = NULL;
    D3D12_RANGE read = {0, cb->asteriaTimingCount * sizeof(Uint64)}, written = {0, 0};
    const char *path = ASTERIA_TimingPath();
    if (!cancel && !cb->asteriaTimingOverflow && cb->asteriaTimingCount > 1 && path) {
        if (!r->asteriaTimingOpenAttempted) {
            r->asteriaTimingOpenAttempted = true;
            r->asteriaTimingFile = SDL_IOFromFile(path, "wb");
            if (r->asteriaTimingFile) SDL_IOprintf(r->asteriaTimingFile,
                "submission,configuration,stage,gpu_ms,render_frame,game_frame,game_tick,game_frame_valid,gpu_start_tick,gpu_end_tick,gpu_frequency\n");
            else SDL_LogWarn(SDL_LOG_CATEGORY_GPU, "Cannot open GPU timing CSV: %s", SDL_GetError());
        }
        if (r->asteriaTimingFile && SUCCEEDED(ID3D12CommandQueue_GetTimestampFrequency(r->commandQueue, &frequency)) && frequency &&
            SUCCEEDED(ID3D12Resource_Map(cb->asteriaTimingReadback, 0, &read, (void **)&ticks))) {
            for (Uint32 i = 1; i < cb->asteriaTimingCount; ++i) {
                if (ticks[i] >= ticks[i-1]) SDL_IOprintf(r->asteriaTimingFile, "%llu,%s,%s,%.9f,%s,%llu,%llu,%llu\n",
                    (unsigned long long)cb->asteriaTimingSerial, cb->asteriaTimingNames[0], cb->asteriaTimingNames[i],
                    (double)(ticks[i] - ticks[i-1]) * 1000.0 / (double)frequency,
                    cb->asteriaTimingFrame[0] ? cb->asteriaTimingFrame : "0,0,0,0",
                    (unsigned long long)ticks[i-1], (unsigned long long)ticks[i], (unsigned long long)frequency);
            }
            ID3D12Resource_Unmap(cb->asteriaTimingReadback, 0, &written);
        }
    }
    cb->asteriaTimingCount = 0;
    cb->asteriaTimingOverflow = false;
    cb->asteriaTimingFrame[0] = '\0';
}
