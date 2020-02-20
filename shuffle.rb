require 'set'
data = File.read(ARGV[0]).split.map(&:to_i)
b, l, max_days, *data = data
scores, *data = data[0...b], *data[b..-1]
libs = []
Library = Struct.new :id, :books, :signup, :throughput, :queue, :first_day
l.times do |i|
  lib = Library.new
  lib.id = i
  lib.queue = []
  n, lib.signup, lib.throughput, *data = data
  lib.books, data = Set.new(data[0...n]), data[n..-1]
  libs << lib
end

Solution = Struct.new :libs
sol = Solution.new

sol.libs = libs.dup
sol.libs.reject!{|l| l.signup > max_days}
sol.libs.shuffle!

day = 0
sol.libs.each do |l|
  l.first_day = day
  day += l.signup
end

done = Set.new
sol.libs.each do |l|
  d = l.first_day
  l.books.each_slice(l.throughput).each_with_index do |s, i|
    d += 1
    s.each do |b|
      next if done.include? b
      l.queue << b
      done << b
    end
    break if d >= max_days
  end
end

libs.reject!{|l| l.queue.empty?}

puts libs.size
sol.libs.each do |l|
  puts "#{l.id} #{l.queue.size}"
  puts l.queue * " " unless l.queue.empty?
end 
