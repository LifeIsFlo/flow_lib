#pragma once
#include "flow_dx11_pixel_shader.h"
#include "flow_dx11_vertex_shader.h"
#include <flow_win32_window.h>
#include "flow_dxfwd.h"
#include <string>

namespace flow::win32
{
    class DX11RenderProtocol
    {
        ID3D11DeviceContext* m_context = nullptr;
        IDXGISwapChain* m_swapChain = nullptr;
        ID3D11Texture2D* m_backBuffer = nullptr;
        ID3D11RenderTargetView* m_renderTargetView = nullptr;
        ID3D11DepthStencilView* m_depthStencilView = nullptr;
        ID3D11Texture2D* m_depthStencilBuffer = nullptr;
        ID3D11RasterizerState* m_rasterizerState = nullptr;
        ID3D11DepthStencilState* m_depthStencilState = nullptr;
        ID3D11BlendState* m_blendState = nullptr;
        ID3D11SamplerState* texture2dSampler = nullptr;
        ID3D11Device* m_device = nullptr;

    public:
        std::string _windowTitle = "DX11 Window";
        UINT _renderWidth = 1920;
        UINT _renderHeight = 1080;
        bool _vSync;
        DX11RenderProtocol(const UINT& windowWidth, const UINT& windowHeight, const std::string& windowTitle, const bool& vSync)
            : _windowTitle(windowTitle), _renderWidth(windowWidth), _renderHeight(windowHeight), _vSync(vSync) {}
        HRESULT Init(const Win32Window* window);
        HRESULT InitD3D(const Win32Window* window);
        HRESULT CreateResources();
        HRESULT ApplyChanges();
        void ClearState();
        void CleanUp();
        void ClearFrame();
        void EndFrame();

        ID3D11DeviceContext* GetContext() const;
        ID3D11Device* GetDevice() const;
        IDXGISwapChain* GetSwapChain() const;

    private:
    };
}
