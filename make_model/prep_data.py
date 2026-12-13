import torch
import torch.nn.functional as F
from torchvision import datasets, transforms
from torch.utils.data import DataLoader

# 1. Настройка устройства (GPU, если доступен, иначе CPU)
device = torch.device("cuda" if torch.cuda.is_available() else "cpu")

# 2. Загрузка и подготовка данных MNIST
transform = transforms.Compose([
    transforms.ToTensor()
])

def to_fixed_point_q4_4(val: float) -> int:
    """Переводит число float в 8-битный формат Q4.4 (беззнаковый байт 0..255)."""
    fixed = int(round(val * (1 << 4)))
    fixed = max(-128, min(127, fixed))
    return fixed & 0xff

def export_test_samples_to_c_u32(test_dataset, filename: str = "mnist_test_data.c", num_samples: int = 10):
    lines = [
        "#include <stdint.h>",
        "",
        "// Первые 10 тестовых изображений MNIST (7x7 = 49 байт -> 49 слов uint32_t)",
        "// Упаковка: первые байты в старших разрядах (MSB), дополнение нулями в младших (LSB)",
        ""
    ]
    
    for idx in range(num_samples):
        img, label = test_dataset[idx]
        
        # MaxPool2d(2): 28x28 -> 7x7 (49 элементов)
        pooled = F.max_pool2d(img.unsqueeze(0), kernel_size=4).squeeze()
        flat_q4_4 = [to_fixed_point_q4_4(val.item()) for val in pooled.flatten()]
        
        # Дополняем список нулями до длины, кратной 4 (для 49 длина уже кратна 4 -> 49 слов)
        rem = len(flat_q4_4) % 4
        if rem != 0:
            flat_q4_4.extend([0x00] * (4 - rem))
            
        # Упаковываем по 4 байта в uint32_t (данные в старших байтах)
        u32_words = []
        for i in range(0, len(flat_q4_4), 4):
            word = (
                (flat_q4_4[i]     << 24) |
                (flat_q4_4[i + 1] << 16) |
                (flat_q4_4[i + 2] << 8)  |
                 flat_q4_4[i + 3]
            )
            u32_words.append(word)
            
        lines.append(f"// Образец #{idx} | Правильная цифра: {label}")
        lines.append(f"const uint32_t test{idx}[{len(u32_words)}] = {{")
        
        # Выводим по 7 слов в строке (49 слов = ровно 7 строк по 7 элементов)
        words_per_line = 7
        for row in range(0, len(u32_words), words_per_line):
            chunk = u32_words[row : row + words_per_line]
            hex_str = ", ".join(f"0x{w:08x}" for w in chunk)
            comma = "," if (row + words_per_line) < len(u32_words) else ""
            lines.append(f"    {hex_str}{comma}")
            
        lines.append("};")
        lines.append("")
        
    labels = [str(test_dataset[i][1]) for i in range(num_samples)]
    lines.append(f"const uint8_t test_labels[{num_samples}] = {{ {', '.join(labels)} }};")
    lines.append("")
    
    with open(filename, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))
        
    print(f"Файл '{filename}' успешно создан ({num_samples} массивов uint32_t по {len(u32_words)} элементов).")

# --- Пример вызова ---
test_dataset = datasets.MNIST(root='./data', train=False, download=True, transform=transform)
export_test_samples_to_c_u32(test_dataset, filename="mnist_test_data.c", num_samples=10)
