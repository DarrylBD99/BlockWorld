#pragma once

#include <Windows.h>
#include <d3d12.h>
#include <vector>
#include <unordered_map>
#include <wincodec.h>
#include <string>

class ImageLoader {
private:
	static bool WICToDXGI(const GUID& wic, DXGI_FORMAT& out) {
		if (IsEqualGUID(wic, GUID_WICPixelFormat32bppBGRA)) { out = DXGI_FORMAT_B8G8R8A8_UNORM; return true; }
		if (IsEqualGUID(wic, GUID_WICPixelFormat32bppRGBA)) { out = DXGI_FORMAT_R8G8B8A8_UNORM; return true; }
		return false;
	}

public:
	struct ImageData {
		std::vector<BYTE> data;
		unsigned int width, height, bitsPerPixel, channels;

		GUID wicPixelFormat;
		DXGI_FORMAT giPixelFormat;
	};

	static bool LoadImageFromDirectory(const std::string& path, ImageData& data) {
		IWICImagingFactory* factory;
		HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));

		if (FAILED(hr)) {
			MessageBoxA(nullptr, "Unable to create WIC Imaging Factory", "Image Load Fail", 0);
			return false;
		}

		// Load Image
		IWICStream* fileStream;
		hr = factory->CreateStream(&fileStream);
		if (FAILED(hr)) {
			MessageBoxA(nullptr, "Unable to create WIC File Stream", "Image Load Fail", 0);
			return false;
		}

		std::wstring path_wstr(path.begin(), path.end());
		hr = fileStream->InitializeFromFilename(path_wstr.c_str(), GENERIC_READ);
		if (FAILED(hr)) {
			MessageBoxA(nullptr, (std::string("Unable to retrieve image from path: ") + path).c_str(), "Image Load Fail", 0);
			return false;
		}

		// Bitmap Decoder
		IWICBitmapDecoder* bitmapDecoder;
		hr = factory->CreateDecoderFromStream(fileStream, nullptr, WICDecodeMetadataCacheOnDemand, &bitmapDecoder);
		if (FAILED(hr)) {
			MessageBoxA(nullptr, "Unable to create bitmap decoder", "Image Load Fail", 0);
			return false;
		}

		IWICBitmapFrameDecode* frameDecoder;
		hr = bitmapDecoder->GetFrame(0, &frameDecoder);
		if (FAILED(hr)) {
			MessageBoxA(nullptr, "Unable to create frame decoder", "Image Load Fail", 0);
			return false;
		}

		// Convert WIC Pixel Data to RGBA (Makes defining DXGI Pixel Data much simpler)
		IWICFormatConverter* converter;
		hr = factory->CreateFormatConverter(&converter);
		if (FAILED(hr)) {
			MessageBoxA(nullptr, "Unable to create format converter", "Image Load Fail", 0);
			return false;
		}

		hr = converter->Initialize(frameDecoder, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
		if (FAILED(hr)) {
			MessageBoxA(nullptr, "Unable to convert image to 32bpp BGRA", "Image Load Fail", 0);
			return false;
		}

		data.wicPixelFormat = GUID_WICPixelFormat32bppRGBA;
		data.giPixelFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
		data.bitsPerPixel = 32;
		data.channels = 4;

		// Retrieve Image Data
		converter->GetSize(&data.width, &data.height);

		unsigned int stride = data.width * 4;
		unsigned int bufferSize = stride * data.height;
		data.data.resize(bufferSize);

		WICRect copyRect;
		copyRect.X = 0;
		copyRect.Y = 0;
		copyRect.Width = data.width;
		copyRect.Height = data.height;
		
		hr = converter->CopyPixels(&copyRect, stride, bufferSize, data.data.data());
		if (FAILED(hr)) {
			MessageBoxA(nullptr, "Unable to Load Image Pixel Data", "Image Load Fail", 0);
			return false;
		}

		return true;
	}
};