INPUT_FILE = "input.txt"

counts = {}
sorted = {}
len = 0

function executeForEachLine(filePath, callback)
	local file = assert(io.open(filePath, "r"))
	for line in file:lines() do
		callback(line)
	end
	file:close()
end

function countNextValue(val)
	if counts[val] then
		counts[val] = counts[val] + 1
		print(val, "+1", "new count:", counts[val])
	else
		print("new val:", val)
		counts[val] = 1
        len = len + 1
	end
end

function calculateAndSort() 
    executeForEachLine(INPUT_FILE, countNextValue)
	for value, count in pairs(counts) do
		table.insert(sorted, { value = value, count = count })
	end

	table.sort(sorted, function(a, b)
		return a.count > b.count
	end)
end

function calculateAnswerPart1()
	return sorted[1].value * sorted[2].value * sorted[3].value
end

function calculateAnswerPart2()
    -- why am i using lua...
	return sorted[len].value * sorted[len - 1].value * sorted[len - 2].value
end


function main()
    calculateAndSort()
	print("The answer to part 1 is:", calculateAnswerPart1())
    print("The answer to part 2 is:", calculateAnswerPart2())
end

main()
