#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <d3dcompiler.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main(int argc, char **argv)
{
    if (argc != 3) return 1;
    std::ifstream source(argv[1]);
    if (!source) return 1;
    std::string code(std::istreambuf_iterator<char>{source}, {});
    std::ofstream output(argv[2]);
    for (std::string name : {"VSMain", "PSMain", "VSDepth", "PSDepth"})
    {
        ID3DBlob *shader = nullptr;
        ID3DBlob *log = nullptr;
        auto hr = D3DCompile(code.data(), code.size(), argv[1], nullptr, nullptr, name.c_str(),
            name.front() == 'V' ? "vs_5_1" : "ps_5_1", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &shader, &log);
        if (log)
        {
            std::cerr << static_cast<char *>(log->GetBufferPointer());
            log->Release();
        }
        if (FAILED(hr)) return 1;
        output << "inline constexpr unsigned char " << name << "[] = {";
        auto bytes = static_cast<unsigned char *>(shader->GetBufferPointer());
        for (size_t i = 0; i < shader->GetBufferSize(); ++i)
            output << (i % 32 ? "" : "\n") << unsigned(bytes[i]) << ',';
        output << "\n};\n";
        shader->Release();
    }
    output.close();
    return !output;
}
