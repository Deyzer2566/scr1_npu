import torch
import torch.nn as nn

def to_fixed_point_q4_4(val: float) -> int:
    """Переводит число float в 8-битный формат Q4.4 (беззнаковый байт 0..255)."""
    fixed = int(round(val * (1 << 4)))
    fixed = max(-128, min(127, fixed))
    return fixed & 0xff

def export_model_to_list(model: nn.Sequential, input_size: int = 784, sig_param: int = 0xef) -> list:
    exported = []
    
    # 1. Входной слой (матрица 1 x 784)
    exported.append(('in', [[(1 << 4) for _ in range(input_size)]]))
    
    current_dim = input_size
    
    # 2. Проходим по слоям модели
    for layer in model:
        if isinstance(layer, nn.Flatten):
            continue
            
        elif isinstance(layer, nn.Linear):
            weights = layer.weight.detach().cpu().numpy()
            
            # Формируем матрицу строго размером [out_features, in_features] без bias
            mul_matrix = [
                [to_fixed_point_q4_4(w) for w in weights[out_idx]]
                for out_idx in range(layer.out_features)
            ]
                
            exported.append(('mul', mul_matrix))
            current_dim = layer.out_features
            
        elif isinstance(layer, nn.Sigmoid):
            # Слой сигмоиды размером 1 x current_dim
            sig_matrix = [[sig_param for _ in range(current_dim)]]
            exported.append(('sig', sig_matrix))
            
    return exported

model = nn.Sequential(
    nn.MaxPool2d(kernel_size=4),
    nn.Flatten(), # Превращаем картинку [batch, 1, 7, 7] в вектор [batch, 49]
    nn.Linear(7*7, 10, bias=False),
    nn.Sigmoid(),
    nn.Linear(10, 10, bias=False),
    nn.Sigmoid()
)
model.load_state_dict(torch.load('model.pt'))
x = torch.ones(1, 1, 28, 28)
for ind, layer in enumerate(model):
    ll = None
    if isinstance(layer, nn.Linear):
        ll = torch.clone(layer.weight)
        ll = ll*16
        ll = torch.round(ll)
        ll[ll>127] = 127
        ll[ll<-127] = -127
        ll = ll/16
        x = nn.functional.linear(x, ll)
    else:
        x = layer(x)
    x *= 16
    x = torch.round(x)
    x[x>127] = 127
    x[x<-127]=-127
    x = x/16
    # if ind >= 2:
    print(layer, [hex(i&0xff) for i in (x*16).int().flatten().tolist()])
    # if ll != None:
        # print([hex(i&0xff) for i in (ll*16).int().flatten().tolist()])
        # print(layer, x*16, x.shape)

# --- Пример использования ---
converted_model = export_model_to_list(model, input_size=7*7, sig_param=0xef)

# Проверка размерностей полученных слоев
for name, matrix in converted_model:
    print(f"Слой: '{name}' | Размерность: {len(matrix)} x {len(matrix[0])}")

with open('model.py','w') as f:
    f.write('model=[')
    f.write(',\n'.join([str(i) for i in converted_model]))
    f.write(']')
