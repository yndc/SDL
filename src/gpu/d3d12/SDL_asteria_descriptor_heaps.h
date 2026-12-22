/* Included inside the Asteria SDL D3D12 backend, after its heap pool helpers. */
static bool ASTERIA_HeapHasSpace(const D3D12DescriptorHeap *heap, Uint32 count)
{
    return heap && (Uint64)heap->currentDescriptorIndex + count <= heap->maxDescriptors;
}

static bool ASTERIA_PrepareDescriptorHeaps(D3D12CommandBuffer *commandBuffer, Uint32 views, Uint32 samplers)
{
    D3D12DescriptorHeap *viewHeap = commandBuffer->gpuDescriptorHeaps[D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV];
    D3D12DescriptorHeap *samplerHeap = commandBuffer->gpuDescriptorHeaps[D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER];
    if (ASTERIA_HeapHasSpace(viewHeap, views) && ASTERIA_HeapHasSpace(samplerHeap, samplers)) {
        return true;
    }

    /* A valid SDL pipeline's per-stage counts fit on one fresh pair. */
    if (views > VIEW_GPU_DESCRIPTOR_COUNT || samplers > SAMPLER_GPU_DESCRIPTOR_COUNT) {
        return SDL_SetError("D3D12 pipeline descriptor tables exceed heap capacity");
    }
    viewHeap = D3D12_INTERNAL_AcquireGPUDescriptorHeapFromPool(commandBuffer, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    if (!viewHeap) {
        return false;
    }
    samplerHeap = D3D12_INTERNAL_AcquireGPUDescriptorHeapFromPool(commandBuffer, D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
    if (!samplerHeap) {
        D3D12_INTERNAL_ReturnGPUDescriptorHeapToPool(commandBuffer->renderer, viewHeap);
        return false;
    }

    /* Keep every issued heap alive until the command buffer's fence retires. */
    D3D12_INTERNAL_TrackGPUDescriptorHeap(commandBuffer, viewHeap);
    D3D12_INTERNAL_TrackGPUDescriptorHeap(commandBuffer, samplerHeap);
    commandBuffer->gpuDescriptorHeaps[0] = viewHeap;
    commandBuffer->gpuDescriptorHeaps[1] = samplerHeap;
    ID3D12DescriptorHeap *heaps[2] = { viewHeap->handle, samplerHeap->handle };
    ID3D12GraphicsCommandList_SetDescriptorHeaps(commandBuffer->graphicsCommandList, 2, heaps);

    /* SetDescriptorHeaps invalidated every table, including unchanged bindings. */
    commandBuffer->needVertexSamplerBind = true;
    commandBuffer->needVertexStorageTextureBind = true;
    commandBuffer->needVertexStorageBufferBind = true;
    commandBuffer->needFragmentSamplerBind = true;
    commandBuffer->needFragmentStorageTextureBind = true;
    commandBuffer->needFragmentStorageBufferBind = true;
    commandBuffer->needComputeSamplerBind = true;
    commandBuffer->needComputeReadOnlyStorageTextureBind = true;
    commandBuffer->needComputeReadOnlyStorageBufferBind = true;
    commandBuffer->needComputeReadWriteBind = true;
    return true;
}
