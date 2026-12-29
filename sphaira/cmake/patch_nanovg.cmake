# Patches the fetched nanovg-deko3d library. Run as a FetchContent PATCH_COMMAND
# and again at configure time (working directory = nanovg source root).
#
# DkRenderer records every nanovg draw call of a frame into one command buffer
# of DynamicCmdSize bytes (128 KiB, ~350 draw calls). A busy frame (a full grid
# of selected save backups: tick, border, badges and owner strip per tile) runs
# out, and deko3d's default handler aborts the app in requestCmdMem.
# The patch gives the command buffer an add-memory callback: when a frame needs
# more, it takes another chunk from the data pool. The chunks live until the
# next frame's fence wait, then go back to the pool. No fixed upper limit.
#
# Step 2 (marker UpdateFragUniformBuffer) is Fire 1.1.x f75dd5a1 parts A. It runs on its own, so a tree
# patched by step 1 alone gets it too:
#  - the fragment uniforms of a frame go to the GPU in one copy, and every draw binds its slice
#    (before: a pushConstants of the whole struct in the command buffer for every draw call);
#  - the texture and the blend state are bound only when they change;
#  - the old buffer was allocate(sizeof(FragmentUniformSize)): the size of a size_t, 8 bytes, not the struct;
#  - the uniform size is a multiple of DK_UNIFORM_BUF_ALIGNMENT, so a slice is a valid uniform buffer address.
# An anchor that is missing in the fetched source skips all of step 2 with a warning.

set(hpp "include/nanovg/dk_renderer.hpp")
set(cpp "source/dk_renderer.cpp")
if(NOT EXISTS "${hpp}" OR NOT EXISTS "${cpp}")
    message(STATUS "[nanovg-patch] sources not found (cwd unexpected), skipping")
    return()
endif()

file(READ "${hpp}" hpp_src)
file(READ "${cpp}" cpp_src)
set(nanovg_changed FALSE)

# replace(<var> <old> <new>): exact one-shot replace, fatal when <old> is missing
macro(nanovg_replace var old new)
    string(FIND "${${var}}" "${old}" pos)
    if(pos EQUAL -1)
        message(FATAL_ERROR "[nanovg-patch] anchor not found: ${old}")
    endif()
    string(REPLACE "${old}" "${new}" ${var} "${${var}}")
endmacro()

# the same, but a missing <old> only sets nanovg_step2_ok to FALSE
macro(nanovg_try_replace var old new)
    string(FIND "${${var}}" "${old}" pos)
    if(pos EQUAL -1)
        message(WARNING "[nanovg-patch] step 2 anchor not found: ${old}")
        set(nanovg_step2_ok FALSE)
    else()
        string(REPLACE "${old}" "${new}" ${var} "${${var}}")
    endif()
endmacro()

# ---- step 1: the command buffer grows on demand ----
if(NOT hpp_src MATCHES "AddDynCmdMem")

nanovg_replace(hpp_src
    "            CCmdMemRing<1> m_dyn_cmd_mem;"
    "            CCmdMemRing<1> m_dyn_cmd_mem;
            std::vector<CMemPool::Handle> m_dyn_cmd_extra;
            static void AddDynCmdMem(void* user, DkCmdBuf cmdbuf, size_t min_size);")

nanovg_replace(cpp_src
    "        m_dyn_cmd_buf = dk::CmdBufMaker{m_device}.create();"
    "        m_dyn_cmd_buf = dk::CmdBufMaker{m_device}.setUserData(this).setCbAddMem(AddDynCmdMem).create();")

nanovg_replace(cpp_src
    "        m_frag_uniform_buffer.destroy();
        m_textures.clear();
    }"
    "        m_frag_uniform_buffer.destroy();
        m_textures.clear();
        for (auto &mem : m_dyn_cmd_extra) {
            mem.destroy();
        }
    }

    void DkRenderer::AddDynCmdMem(void* user, DkCmdBuf cmdbuf, size_t min_size) {
        auto *self = static_cast<DkRenderer*>(user);
        const size_t size = min_size > DynamicCmdSize ? min_size : DynamicCmdSize;
        CMemPool::Handle mem = self->m_data_mem_pool.allocate(size, DK_CMDMEM_ALIGNMENT);
        if (!mem) {
            return; /* deko3d reports the failure itself */
        }
        dkCmdBufAddMemory(cmdbuf, mem.getMemBlock(), mem.getOffset(), mem.getSize());
        self->m_dyn_cmd_extra.push_back(mem);
    }")

# begin() waits for the previous frame's fence, so its extra chunks are free now
nanovg_replace(cpp_src
    "            m_dyn_cmd_mem.begin(m_dyn_cmd_buf);"
    "            m_dyn_cmd_mem.begin(m_dyn_cmd_buf);
            for (auto &mem : m_dyn_cmd_extra) {
                mem.destroy();
            }
            m_dyn_cmd_extra.clear();")

set(nanovg_changed TRUE)
message(STATUS "[nanovg-patch] dynamic command buffer grows on demand")
endif()

# ---- step 2: one uniform upload per frame, state bound on change ----
if(NOT hpp_src MATCHES "UpdateFragUniformBuffer")
    set(nanovg_step2_ok TRUE)
    set(hpp2 "${hpp_src}")
    set(cpp2 "${cpp_src}")

    nanovg_try_replace(hpp2
        "static constexpr size_t FragmentUniformSize = sizeof(DKNVGfragUniforms) + 4 - sizeof(DKNVGfragUniforms) % 4;"
        "static constexpr size_t FragmentUniformSize = (sizeof(DKNVGfragUniforms) + DK_UNIFORM_BUF_ALIGNMENT - 1) & ~(size_t)(DK_UNIFORM_BUF_ALIGNMENT - 1);")
    nanovg_try_replace(hpp2
        "            int m_last_image_descriptor = 0;"
        "            int m_last_image_descriptor = 0;
            int m_bound_image = 0; /* texture bound in the frame being recorded */")
    nanovg_try_replace(hpp2
        "            void UpdateVertexBuffer(const void *data, size_t size);"
        "            void UpdateVertexBuffer(const void *data, size_t size);
            void UpdateFragUniformBuffer(const void *data, size_t size);")

    # the buffer is made in UpdateFragUniformBuffer, sized by the frame (it was 8 bytes: the size of a size_t)
    nanovg_try_replace(cpp2
        "        m_frag_uniform_buffer = m_data_mem_pool.allocate(sizeof(FragmentUniformSize), DK_UNIFORM_BUF_ALIGNMENT);
"
        "")
    nanovg_try_replace(cpp2
        "        m_last_image_descriptor = free_image_descriptor;
        return free_image_descriptor;"
        "        if (free_image_descriptor > m_last_image_descriptor) {
            m_last_image_descriptor = free_image_descriptor;
        }
        return free_image_descriptor;")
    nanovg_try_replace(cpp2
        "    void DkRenderer::SetUniforms(const DKNVGcontext &ctx, int offset, int image) {
        m_dyn_cmd_buf.pushConstants(m_frag_uniform_buffer.getGpuAddr(), m_frag_uniform_buffer.getSize(), 0, ctx.fragSize, ctx.uniforms + offset);
        m_dyn_cmd_buf.bindUniformBuffer(DkStage_Fragment, 0, m_frag_uniform_buffer.getGpuAddr(), m_frag_uniform_buffer.getSize());
"
        "    void DkRenderer::UpdateFragUniformBuffer(const void *data, size_t size) {
        if (size == 0) {
            return;
        }

        /* The previous frame's fence was waited for in Flush, the GPU is done with the old buffer. */
        if (m_frag_uniform_buffer && m_frag_uniform_buffer.getSize() < size) {
            m_frag_uniform_buffer.destroy();
        }

        if (!m_frag_uniform_buffer) {
            const size_t min_size = 64 * FragmentUniformSize;
            m_frag_uniform_buffer = m_data_mem_pool.allocate(size < min_size ? min_size : size, DK_UNIFORM_BUF_ALIGNMENT);
        }

        if (m_frag_uniform_buffer) {
            memcpy(m_frag_uniform_buffer.getCpuAddr(), data, size);
        }
    }

    void DkRenderer::SetUniforms(const DKNVGcontext &ctx, int offset, int image) {
        if (m_frag_uniform_buffer) {
            m_dyn_cmd_buf.bindUniformBuffer(DkStage_Fragment, 0, m_frag_uniform_buffer.getGpuAddr() + offset, ctx.fragSize);
        }

        if (image == 0 || image == m_bound_image) {
            return;
        }
")
    nanovg_try_replace(cpp2
        "        m_dyn_cmd_buf.bindTextures(DkStage_Fragment, 0, dkMakeTextureHandle(image_desc_id, sampler_id));
"
        "        m_dyn_cmd_buf.bindTextures(DkStage_Fragment, 0, dkMakeTextureHandle(image_desc_id, sampler_id));
        m_bound_image = image;
")
    nanovg_try_replace(cpp2
        "            this->UpdateVertexBuffer(ctx.verts, ctx.nverts * sizeof(NVGvertex));
"
        "            this->UpdateVertexBuffer(ctx.verts, ctx.nverts * sizeof(NVGvertex));
            this->UpdateFragUniformBuffer(ctx.uniforms, ctx.nuniforms * ctx.fragSize);

            /* Make the CPU writes to the vertex and uniform buffers visible to the GPU. */
            m_dyn_cmd_buf.barrier(DkBarrier_None, DkInvalidateFlags_Shader | DkInvalidateFlags_L2Cache);
")
    nanovg_try_replace(cpp2
        "            /* Iterate over calls. */
            for (int i = 0; i < ctx.ncalls; i++) {
                const DKNVGcall &call = ctx.calls[i];

                /* Perform blending. */
                m_dyn_cmd_buf.bindBlendStates(0, { dk::BlendState{}.setFactors(static_cast<DkBlendFactor>(call.blendFunc.srcRGB), static_cast<DkBlendFactor>(call.blendFunc.dstRGB), static_cast<DkBlendFactor>(call.blendFunc.srcAlpha), static_cast<DkBlendFactor>(call.blendFunc.dstRGB)) });
"
        "            m_bound_image = 0;
            bool has_blend = false;
            DKNVGblend last_blend{};

            /* Iterate over calls. */
            for (int i = 0; i < ctx.ncalls; i++) {
                const DKNVGcall &call = ctx.calls[i];

                /* Perform blending, only when the state changes. */
                if (!has_blend ||
                    call.blendFunc.srcRGB != last_blend.srcRGB ||
                    call.blendFunc.dstRGB != last_blend.dstRGB ||
                    call.blendFunc.srcAlpha != last_blend.srcAlpha ||
                    call.blendFunc.dstAlpha != last_blend.dstAlpha) {
                    m_dyn_cmd_buf.bindBlendStates(0, { dk::BlendState{}.setFactors(static_cast<DkBlendFactor>(call.blendFunc.srcRGB), static_cast<DkBlendFactor>(call.blendFunc.dstRGB), static_cast<DkBlendFactor>(call.blendFunc.srcAlpha), static_cast<DkBlendFactor>(call.blendFunc.dstAlpha)) });
                    last_blend = call.blendFunc;
                    has_blend = true;
                }
")

    if(nanovg_step2_ok)
        set(hpp_src "${hpp2}")
        set(cpp_src "${cpp2}")
        set(nanovg_changed TRUE)
        message(STATUS "[nanovg-patch] one fragment uniform upload per frame")
    else()
        message(WARNING "[nanovg-patch] step 2 skipped: the fetched nanovg differs from the one it was written for")
    endif()
endif()

# ---- step 3: BindDescriptorSets (Fire 1.1.x nanovg-descriptors.patch) ----
# The image and sampler descriptor sets are bound once, at start. The video player (Switch 1) binds its own
# for its draw, and calls this afterwards so that the nanovg pass that follows finds its own again.
if(NOT hpp_src MATCHES "BindDescriptorSets")
    nanovg_replace(hpp_src
        "            ~DkRenderer();
"
        "            ~DkRenderer();

            /* They are only bound once, call this after something else used its own. */
            void BindDescriptorSets(dk::CmdBuf cmd_buf) {
                m_sampler_descriptor_set.bindForSamplers(cmd_buf);
                m_image_descriptor_set.bindForImages(cmd_buf);
            }
")
    set(nanovg_changed TRUE)
    message(STATUS "[nanovg-patch] BindDescriptorSets")
endif()

if(nanovg_changed)
    file(WRITE "${hpp}" "${hpp_src}")
    file(WRITE "${cpp}" "${cpp_src}")
endif()

# ---- step 4: out of memory is an error, not an abort (Fire 1.1.5 nanovg-oom + nanovg-texture-recovery) ----
# deko3d aborts the app when it cannot allocate a memory block itself, so the pool gives it the storage. A picture
# that does not fit gives image 0, and a font atlas that did not reach the GPU is sent again with the next text.
file(READ "include/nanovg/framework/CMemPool.h" pool_src)
if(NOT pool_src MATCHES "m_storage")
    execute_process(
        COMMAND patch -p1 --forward --batch --no-backup-if-mismatch -i "${CMAKE_CURRENT_LIST_DIR}/../../assets/patches/nanovg-oom.patch"
        RESULT_VARIABLE nanovg_oom_result
    )
    if(NOT nanovg_oom_result EQUAL 0)
        message(FATAL_ERROR "[nanovg-patch] nanovg-oom.patch does not apply: ${nanovg_oom_result}")
    endif()
    message(STATUS "[nanovg-patch] out of memory is an error, not an abort")
endif()

# ---- step 5: an RGBA image that is made without data can be drawn into (ui/offscreen.cpp) ----
file(READ "${hpp}" hpp_src)
file(READ "${cpp}" cpp_src)
if(NOT hpp_src MATCHES "GetRenderTarget")
    nanovg_replace(hpp_src
        "            void UpdateViewSize(unsigned int view_width, unsigned int view_height);"
        "            void UpdateViewSize(unsigned int view_width, unsigned int view_height);

            /* An RGBA image that was made without data, else nullptr. */
            dk::Image *GetRenderTarget(int id);")
    nanovg_replace(cpp_src
        "    void DkRenderer::UpdateViewSize("
        "    dk::Image *DkRenderer::GetRenderTarget(int id) {
        const auto texture = this->FindTexture(id);
        return texture != nullptr && texture->GetDescriptor().type == NVG_TEXTURE_RGBA ? &texture->GetImage() : nullptr;
    }

    void DkRenderer::UpdateViewSize(")
    nanovg_replace(cpp_src
        "dk::ImageLayoutMaker{device}.setFlags(0)."
        "dk::ImageLayoutMaker{device}.setFlags(type == NVG_TEXTURE_RGBA && data == nullptr ? DkImageFlags_UsageRender : 0).")
    file(WRITE "${hpp}" "${hpp_src}")
    file(WRITE "${cpp}" "${cpp_src}")
    message(STATUS "[nanovg-patch] images to draw into")
endif()
