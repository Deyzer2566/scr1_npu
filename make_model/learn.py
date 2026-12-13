import torch
import torch.nn as nn
import torch.nn.functional as F
import torch.optim as optim
from torchvision import datasets, transforms
from torch.utils.data import DataLoader

# 1. Настройка устройства (GPU, если доступен, иначе CPU)
device = torch.device("cuda" if torch.cuda.is_available() else "cpu")

# 2. Загрузка и подготовка данных MNIST
transform = transforms.Compose([
    transforms.ToTensor()
])

train_dataset = datasets.MNIST(root='./data', train=True, download=True, transform=transform)
test_dataset = datasets.MNIST(root='./data', train=False, download=True, transform=transform)

train_loader = DataLoader(train_dataset, batch_size=64, shuffle=True)
test_loader = DataLoader(test_dataset, batch_size=1000, shuffle=False)

# 3. Определение вашей модели
model = nn.Sequential(
    nn.MaxPool2d(kernel_size=4),
    nn.Flatten(), # Превращаем картинку [batch, 1, 7, 7] в вектор [batch, 49]
    nn.Linear(7*7, 10, bias=False),
    nn.Sigmoid(),
    nn.Linear(10, 10, bias=False),
    nn.Sigmoid()
).to(device)

# 4. Функция потерь и оптимизатор
# Так как на выходе Sigmoid (числа от 0 до 1 для каждого из 10 нейронов), используем BCELoss
criterion = nn.BCELoss()
# Для сигмоид лучше взять learning rate побольше (например, 0.01 для Adam), чтобы избежать затухания градиентов
optimizer = optim.Adam(model.parameters(), lr=0.01)

# 5. Цикл обучения
epochs = 5
for epoch in range(epochs):
    model.train()
    total_loss = 0
    for data, target in train_loader:
        data, target = data.to(device), target.to(device)
        
        # Переводим метки классов (например, цифру 3) в вектор из нулей и одной единицы: [0, 0, 0, 1, 0, ...]
        target_one_hot = F.one_hot(target, num_classes=10).float()
        
        optimizer.zero_grad()
        output = model(data)
        loss = criterion(output, target_one_hot)
        loss.backward()
        optimizer.step()
        
        total_loss += loss.item()
        
    print(f"Эпоха {epoch+1}/{epochs} | Средний Loss: {total_loss / len(train_loader):.4f}")

# 6. Оценка точности на тестовой выборке
model.eval()
correct = 0
with torch.no_grad():
    for data, target in test_loader:
        data, target = data.to(device), target.to(device)
        output = model(data)
        # Предсказанный класс — индекс нейрона с максимальным значением сигмоиды
        pred = output.argmax(dim=1)
        correct += pred.eq(target).sum().item()

accuracy = 100. * correct / len(test_dataset)
print(f"\nТочность на тестовых данных: {accuracy:.2f}%")
torch.save(model.state_dict(), 'model.pt')
