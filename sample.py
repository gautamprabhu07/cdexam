# Simple Python Test
def calculate_area(radius):
    pi = 3.14
    area = pi * (radius ** 2)
    return area

result = calculate_area(5)
if result > 10:
    print("Large Area")