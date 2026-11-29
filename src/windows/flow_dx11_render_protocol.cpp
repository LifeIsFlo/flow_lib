#include "flow_dx11_render_protocol.h"
#include "flow_asset_database.h"
#include "flow_io.h"

namespace flow::win32
{
    HRESULT DX11RenderProtocol::Init(const Win32Window* window)
    {
        HRESULT hr = InitD3D(window);
        if (FAILED(hr))
            return hr;

        return S_OK;
    }

    HRESULT DX11RenderProtocol::InitD3D(const Win32Window* window)
    {
        DXGI_SWAP_CHAIN_DESC scd = {};
        scd.BufferCount = 2;
        scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        scd.BufferDesc.Width = _renderWidth;
        scd.BufferDesc.Height = _renderHeight;
        scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        scd.OutputWindow = window->get_handle();
        scd.SampleDesc.Count = 1;
        scd.Windowed = TRUE;
        scd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
        scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

        D3D_FEATURE_LEVEL featureLevels[] = {D3D_FEATURE_LEVEL_11_0};

        // Create Device, Context, and Swap Chain
        HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
                                                   D3D11_CREATE_DEVICE_DEBUG, featureLevels, 1, D3D11_SDK_VERSION, &scd,
                                                   &m_swapChain, &m_device, nullptr, &m_context);
        if (FAILED(hr))
            return hr;

        ApplyChanges();

        return S_OK;
    }

    HRESULT DX11RenderProtocol::CreateResources()
    {
        std::vector<D3D11_INPUT_ELEMENT_DESC> ILDesc = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UINT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"CAMERA_POS", 0, DXGI_FORMAT_R32G32B32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_INSTANCE_DATA, 1}};

        D3D11_SAMPLER_DESC samplerDesc = {};
        samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
        samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        samplerDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
        samplerDesc.MinLOD = 0;
        samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

        HRESULT hr = m_device->CreateSamplerState(&samplerDesc, &texture2dSampler);
        if (FAILED(hr))
            return hr;

        D3D11_BLEND_DESC blendDesc = {};
        blendDesc.RenderTarget[0].BlendEnable = true;                                   // 4. Turn blending ON/OFF
        blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;                     // 5. RGB Source multiplier
        blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;                // 6. RGB Destination multiplier
        blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;                         // 7. RGB Equation operator
        blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;                      // 8. Alpha Source multiplier
        blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;                    // 9. Alpha Destination multiplier
        blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;                    // 10. Alpha Equation operator
        blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL; // 11. Channel toggles
        blendDesc.AlphaToCoverageEnable = false;

        hr = m_device->CreateBlendState(&blendDesc, &m_blendState);
        if (FAILED(hr))
            return hr;

        D3D11_RASTERIZER_DESC rasterizerDesc = {};
        rasterizerDesc.FillMode = D3D11_FILL_SOLID;
        rasterizerDesc.CullMode = D3D11_CULL_BACK;
        rasterizerDesc.FrontCounterClockwise = false;
        rasterizerDesc.MultisampleEnable = true;

        hr = m_device->CreateRasterizerState(&rasterizerDesc, &m_rasterizerState);
        if (FAILED(hr))
            return hr;

        D3D11_DEPTH_STENCIL_DESC depthStencilDesc = {};
        depthStencilDesc.DepthEnable = true;
        depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        depthStencilDesc.DepthFunc = D3D11_COMPARISON_LESS;

        hr = m_device->CreateDepthStencilState(&depthStencilDesc, &m_depthStencilState);
        if (FAILED(hr))
            return hr;

        return S_OK;
    }

    HRESULT DX11RenderProtocol::ApplyChanges()
    {
        m_context->OMSetRenderTargets(0, nullptr, nullptr);

        if (m_depthStencilView)
        {
            m_depthStencilView->Release();
            m_depthStencilView = nullptr;
        }

        if (m_depthStencilBuffer)
        {
            m_depthStencilBuffer->Release();
            m_depthStencilBuffer = nullptr;
        }

        if (m_renderTargetView)
        {
            m_renderTargetView->Release();
            m_renderTargetView = nullptr;
        }

        if (m_backBuffer)
        {
            m_backBuffer->Release();
            m_backBuffer = nullptr;
        }

        HRESULT hr = m_swapChain->ResizeBuffers(0, _renderWidth, _renderHeight, DXGI_FORMAT_UNKNOWN, 0);
        if (FAILED(hr))
            return hr;

        hr = m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&m_backBuffer));
        if (FAILED(hr))
            return hr;

        hr = m_device->CreateRenderTargetView(m_backBuffer, nullptr, &m_renderTargetView);
        if (FAILED(hr))
            return hr;

        D3D11_TEXTURE2D_DESC depthStencilViewTextureDesc = {};
        depthStencilViewTextureDesc.Usage = D3D11_USAGE_DEFAULT;
        depthStencilViewTextureDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        depthStencilViewTextureDesc.SampleDesc.Count = 1;
        depthStencilViewTextureDesc.SampleDesc.Quality = 0;
        depthStencilViewTextureDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
        depthStencilViewTextureDesc.Height = _renderHeight;
        depthStencilViewTextureDesc.Width = _renderWidth;
        depthStencilViewTextureDesc.MipLevels = 1;
        depthStencilViewTextureDesc.ArraySize = 1;
        depthStencilViewTextureDesc.CPUAccessFlags = 0;
        depthStencilViewTextureDesc.MiscFlags = 0;

        hr = m_device->CreateTexture2D(&depthStencilViewTextureDesc, nullptr, &m_depthStencilBuffer);
        if (FAILED(hr))
            return hr;

        hr = m_device->CreateDepthStencilView(m_depthStencilBuffer, nullptr, &m_depthStencilView);
        if (FAILED(hr))
            return hr;

        return S_OK;
    }

    void DX11RenderProtocol::ClearState()
    {
        m_context->ClearState();
        m_context->Flush();
    }

    void DX11RenderProtocol::CleanUp()
    {
        if (m_context)
        {
            m_context->ClearState();
            m_context->Flush();
        }
        if (m_blendState)
        {
            m_blendState->Release();
            m_blendState = nullptr;
        }
        if (texture2dSampler)
        {
            texture2dSampler->Release();
            texture2dSampler = nullptr;
        }
        if (m_renderTargetView)
        {
            m_renderTargetView->Release();
            m_renderTargetView = nullptr;
        }
        if (m_depthStencilBuffer)
        {
            m_depthStencilBuffer->Release();
            m_depthStencilBuffer = nullptr;
        }
        if (m_depthStencilState)
        {
            m_depthStencilState->Release();
            m_depthStencilState = nullptr;
        }
        if (m_depthStencilView)
        {
            m_depthStencilView->Release();
            m_depthStencilView = nullptr;
        }
        if (m_backBuffer)
        {
            m_backBuffer->Release();
            m_backBuffer = nullptr;
        }
        if (m_context)
        {
            m_context->Release();
            m_context = nullptr;
        }
        if (m_swapChain)
        {
            m_swapChain->Release();
            m_swapChain = nullptr;
        }
        if (m_rasterizerState)
        {
            m_rasterizerState->Release();
            m_rasterizerState = nullptr;
        }
        if (m_device)
        {
            ID3D11Debug* debug = nullptr;

            if (SUCCEEDED(m_device->QueryInterface(IID_PPV_ARGS(&debug))))
            {
                debug->ReportLiveDeviceObjects(D3D11_RLDO_DETAIL);
                debug->Release();
            }

            flow::io::Console::WriteLine("device references: " + std::to_string(m_device->Release()));
            m_device = nullptr;
        }
    }

    void DX11RenderProtocol::EndFrame()
    {
        m_swapChain->Present(_vSync, 0);
    }

    // Getters
    ID3D11DeviceContext* DX11RenderProtocol::GetContext() const
    {
        return m_context;
    }

    ID3D11Device* DX11RenderProtocol::GetDevice() const
    {
        return m_device;
    }

    IDXGISwapChain* DX11RenderProtocol::GetSwapChain() const
    {
        return m_swapChain;
    }
} // namespace flow::win32