
using Godot;
using System.Collections.Generic;

public partial class PickupPool : Node2D
{
	private readonly List<PickupItem> _availableItems = new();

	public override void _Ready()
	{
		foreach (Node child in GetChildren())
		{
			if (child is PickupItem item)
			{
				_availableItems.Add(item);
				item.SetPool(this);
			}
		}

		GD.Print($"Object Pool создан. Предметов: {_availableItems.Count}");
	}

	public void ReturnItem(PickupItem item)
	{
		if (!_availableItems.Contains(item))
		{
			_availableItems.Add(item);
		}

		item.HideItem();

		GD.Print($"Предмет возвращён в пул. Свободно: {_availableItems.Count}");
	}
}
